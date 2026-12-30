// SPDX-License-Identifier: MIT
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;

sealed class Install {
    readonly string game,user,receipt;
    readonly List<Entry> rows=new List<Entry>();
    public string Locations { get { return "游戏目录："+game+"\n用户目录："+user; } }

    sealed class Entry {
        public string key,root,path,owner;
    }
    bool installed;
    string previous;
    string Proxy { get { return Path.Combine(game,"d3d9.dll"); } }
    string Previous { get { return Path.Combine(game,"d3d9."+previous+".dll"); } }

    static bool Exists(string path) {
        try {
            File.GetAttributes(path);
            return true;
        } catch(FileNotFoundException){return false;}
          catch(DirectoryNotFoundException){return false;}
    }

    static bool Below(string path,string root) {
        return path.StartsWith(root.TrimEnd('\\')+"\\",StringComparison.OrdinalIgnoreCase);
    }

    [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
    static extern SafeFileHandle CreateFile(string path,uint access,FileShare share,
        IntPtr security,FileMode mode,uint flags,IntPtr template);
    [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)]
    static extern uint GetFinalPathNameByHandle(SafeFileHandle file,StringBuilder path,uint size,uint flags);

    // Resolve existing junctions, then append any not-yet-created components.
    static string Physical(string path) {
        if(!Exists(path)){
            string parent=Path.GetDirectoryName(path);
            if(parent==null)throw new DirectoryNotFoundException(path);
            return Path.Combine(Physical(parent),Path.GetFileName(path));
        }
        using(var file=CreateFile(path,0,FileShare.ReadWrite|FileShare.Delete,IntPtr.Zero,
                                  FileMode.Open,0x02000000,IntPtr.Zero)){
            if(!file.IsInvalid){
                uint size=GetFinalPathNameByHandle(file,null,0,0);
                if(size!=0){
                    var result=new StringBuilder(checked((int)size));
                    uint n=GetFinalPathNameByHandle(file,result,size,0);
                    if(n>0 && n<size)return result.ToString();
                }
            }
            throw new IOException("无法解析安装路径\n"+path+"\n"+
                new System.ComponentModel.Win32Exception(Marshal.GetLastWin32Error()).Message);
        }
    }

    void Check(string path,string root) {
        if(!Below(path,root) || Path.GetFullPath(path)!=path || path.IndexOf(':',2)>=0 ||
           path.Equals(receipt,StringComparison.OrdinalIgnoreCase))
            throw new IOException("无效目标路径\n"+path);
        string boundary=Physical(root);
        for(string d=path;!String.Equals(d,root,StringComparison.OrdinalIgnoreCase);d=Path.GetDirectoryName(d)){
            if(d==null || !Below(Physical(d),boundary))
                throw new IOException("目标超出安装目录\n"+d);
        }
    }

    internal static string Option(string[] args) {
        foreach(string arg in args.Reverse())
            if(arg.StartsWith("-userdir=",StringComparison.OrdinalIgnoreCase)){
                if(arg.Length==9)throw new IOException("-userdir= 后缺少用户目录。");
                return arg.Substring(9);
            }
        return "";
    }

    internal static string UserDirectory(string documents,string option) {
        if(!String.IsNullOrEmpty(option))return Path.GetFullPath(option);
        if(String.IsNullOrEmpty(documents))throw new IOException("无法定位系统文档目录。");
        return Path.Combine(documents,"Paradox Interactive","Stellaris");
    }

    public static Install Open(string root,string option) {
        return new Install(root,String.IsNullOrEmpty(option)?Environment.GetFolderPath(
            Environment.SpecialFolder.MyDocuments,Environment.SpecialFolderOption.DoNotVerify):null,option);
    }
    internal Install(string root,string documents):this(root,documents,"") {}
    internal Install(string root,string documents,string option) {
        if(String.IsNullOrEmpty(root)||!File.Exists(Path.Combine(root,"stellaris.exe")))
            throw new IOException("请选择 Steam 库中群星的 stellaris.exe。");
        game=Path.GetFullPath(root);
        if(game!=Path.GetPathRoot(game))game=game.TrimEnd('\\');
        user=UserDirectory(documents,String.IsNullOrEmpty(option)?option:Path.Combine(game,option));
        if(user!=Path.GetPathRoot(user))user=user.TrimEnd('\\');
        receipt=Path.Combine(game,"MIS.install");
        if(!Below(Physical(receipt),Physical(game)))throw new IOException("清单超出游戏目录\n"+receipt);
        if(!File.Exists(receipt))return;
        try {
            ReadReceipt();
            installed=true;
        } catch(InvalidDataException) {
            // A foreign or incomplete manifest conveys no ownership.
            rows.Clear();
            previous=null;
        }
    }

    void ReadReceipt() {
        var lines=File.ReadAllLines(receipt);
        var header=lines.Length==0?new string[0]:lines[0].Split('\t');
        bool legacy=header.Length==3 && header[0]=="MIS";
        if(!legacy && (lines.Length==0 || lines[0]!="MIS\t2"))throw new InvalidDataException("安装清单损坏。");
        foreach(string line in lines.Skip(1)){
            var fields=line.Split('\t');
            string key=fields[0];
            if(!legacy && key=="P" && fields.Length==2 && rows.Count==0 && previous==null &&
               System.Text.RegularExpressions.Regex.IsMatch(fields[1],"^[0-9a-f]{32}$")){
                previous=fields[1];
                Check(Previous,game);
                continue;
            }
            if(fields.Length!=(legacy?2:4) ||
               (key!="D" && !System.Text.RegularExpressions.Regex.IsMatch(key,@"^\d+ \d+ \d+$")))
                throw new InvalidDataException("安装清单损坏。");
            string rootDir,relative,owner="";
            if(legacy){
                string old=fields[1];
                if(key=="D" && (old==header[2] || old==Path.GetDirectoryName(header[2])))continue;
                int index=Below(old,header[2])?2:Below(old,header[1])?1:0;
                if(index==0)throw new IOException("无效目标路径\n"+old);
                rootDir=index==1?game:user;
                relative=Relative(old,header[index]);
            } else {
                if(fields[1]!="G" && fields[1]!="U")throw new InvalidDataException("安装清单损坏。");
                rootDir=fields[1]=="G"?game:user;
                relative=fields[2];
                owner=fields[3];
            }
            string path=Path.Combine(rootDir,relative);
            Check(path,rootDir);
            rows.Add(new Entry {key=key,root=rootDir,path=path,owner=owner});
        }
        // Older v2 labels mixed descriptor stems and content directories. Recover
        // the installed identity from the actual file rows, even after a move.
        foreach(var group in rows.Where(r=>r.key!="D" && r.owner.StartsWith("mod:",StringComparison.OrdinalIgnoreCase))
                                 .GroupBy(r=>r.owner,StringComparer.OrdinalIgnoreCase)){
            var mods=new ModFiles(user,group.Where(r=>r.root==user).Select(r=>r.path));
            if(mods.owner!=null)
                foreach(var row in group)row.owner=mods.owner;
        }
    }

    static string Relative(string path,string root) {
        return path.Substring(root.TrimEnd('\\').Length+1);
    }

    // Never follow a link in the supplied tree. Nothing from the package is run.
    static bool Source(string path) {
        if(!Exists(path))return false;
        if((File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)
            throw new IOException("请将解压包中的链接换成普通文件或目录\n"+path);
        return true;
    }

    sealed class SourceFile {
        public string path,root;
    }

    void Plan(string source,string target,string root,Dictionary<string,SourceFile> files) {
        if(!Source(source))return;
        foreach(string p in Directory.EnumerateFileSystemEntries(source)){
            string dest=Path.Combine(target,Path.GetFileName(p));
            Check(dest,root);
            if(!Source(p))throw new IOException("源文件已变更\n"+p);
            if(Directory.Exists(p))Plan(p,dest,root,files);
            else {
                files.Add(dest,new SourceFile {path=p,root=root});
            }
        }
    }

    static void Move(string path,string dest) {
        if(Directory.Exists(path))Directory.Move(path,dest);
        else File.Move(path,dest);
    }

    static void Save(string path,Dictionary<string,string> saved) {
        string backup=path+"."+Guid.NewGuid().ToString("N")+".bak";
        Move(path,backup);
        saved.Add(path,backup);
    }

    void Parents(string dir,string root,List<string> created,Dictionary<string,string> saved) {
        if(Directory.Exists(dir))return;
        if(dir!=root)Parents(Path.GetDirectoryName(dir),root,created,saved);
        if(dir!=root && File.Exists(dir))Save(dir,saved);
        Directory.CreateDirectory(dir);
        created.Add(dir);
        if(dir!=root)rows.Add(new Entry {key="D",root=root,path=dir});
    }

    static string Stamp(string path) {
        var f=new FileInfo(path);
        return f.Length+" "+f.CreationTimeUtc.Ticks+" "+f.LastWriteTimeUtc.Ticks;
    }

    static void RemoveEmpty(string dir) {
        if(Directory.Exists(dir)&&!Directory.EnumerateFileSystemEntries(dir).Any())
            Directory.Delete(dir,false);
    }

    // Loose files have no package identity. Reinstalling one cannot retire another.
    const string Loose="files";

    static bool SameBytes(string first,string second) {
        using(var a=new BinaryReader(File.OpenRead(first)))
        using(var b=new BinaryReader(File.OpenRead(second))){
            if(a.BaseStream.Length!=b.BaseStream.Length)return false;
            while(a.BaseStream.Position<a.BaseStream.Length)
                if(!a.ReadBytes(65536).SequenceEqual(b.ReadBytes(65536)))return false;
            return true;
        }
    }

    // Only outer .mod files identify a work when present. A content directory
    // can be renamed independently or have the stem of another descriptor.
    sealed class ModFiles {
        public readonly string owner;
        public readonly HashSet<string> descriptors=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        readonly HashSet<string> folders=new HashSet<string>(StringComparer.OrdinalIgnoreCase);

        public ModFiles(string user,IEnumerable<string> paths) {
            string root=Path.Combine(user,"mod");
            foreach(string path in paths.Where(p=>Below(p,root))){
                string name=Relative(path,root);
                int sep=name.IndexOf('\\');
                if(sep>=0)folders.Add(Path.Combine(root,name.Substring(0,sep)));
                else if(name.EndsWith(".mod",StringComparison.OrdinalIgnoreCase))descriptors.Add(path);
            }
            if(descriptors.Count==0 && folders.Count==0)return;
            // Keep directory-only works distinct from equally named descriptors.
            var names=descriptors.Count>0 ? descriptors.Select(Path.GetFileNameWithoutExtension)
                                         : folders.Select(p=>Path.GetFileName(p)+"\\");
            owner="mod:"+String.Join("|",names.OrderBy(n=>n,StringComparer.OrdinalIgnoreCase));
        }

        // An ownerless receipt gives evidence only for the paths actually supplied.
        public bool Contains(string path) {
            return descriptors.Contains(path) || folders.Any(dir=>Below(path,dir));
        }
    }

    public List<string> Copy(string package) {
        return Apply(package,false);
    }

    public List<string> RemoveWork(string package) {
        return Apply(package,true);
    }

    List<string> Apply(string package,bool removeWork) {
        var kept=new List<string>();

        var files=new Dictionary<string,SourceFile>(StringComparer.OrdinalIgnoreCase);
        if(!Exists(package))throw new IOException("找不到解压包。");
        string proxy=Proxy;
        string oldProxy=previous;
        Plan(Path.Combine(package,"game"),game,game,files);
        Plan(Path.Combine(package,"documents"),user,user,files);
        if(files.Count==0)throw new IOException("请选择含 game 或 documents 文件的解压目录。");
        var backups=new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
        var saved=new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
        var prior=new List<Entry>(rows);
        var mods=new ModFiles(user,files.Keys.Where(p=>files[p].root==user));
        string owner=mods.owner ?? (files.ContainsKey(proxy)?"game:d3d9.dll":Loose);
        var owned=new HashSet<Entry>(prior.Where(r=>r.key!="D" && owner!=Loose &&
            (String.Equals(r.owner,owner,StringComparison.OrdinalIgnoreCase) ||
             (!removeWork && String.IsNullOrEmpty(r.owner) && r.root==user && mods.Contains(r.path)))));
        if(removeWork){
            if(mods.descriptors.Count!=1 || files.ContainsKey(proxy) ||
               !owned.Any(r=>mods.descriptors.Contains(r.path)) ||
               owned.Any(r=>String.Equals(r.path,proxy,StringComparison.OrdinalIgnoreCase)))
                throw new IOException("请选择已独立安装的单个作品解压目录。旧版无归属清单请先升级该作品。");
            // Withdraw the whole work through the same transaction as an upgrade.
            files.Clear();
        }

        // Check every claim before moving any old file, including withdrawn ones.
        foreach(var row in prior){
            SourceFile incoming;
            if(row.key=="D" || owned.Contains(row))continue;
            bool replacing=files.TryGetValue(row.path,out incoming);
            // Backing up a blocking parent or a whole directory would also move
            // another work's registered file. Reject before the first move.
            if(!replacing && !files.Keys.Any(p=>Below(p,row.path) || Below(row.path,p)))continue;
            // Pre-v2 game entries had no owner. Preserve in-place migration for identified packages.
            if(replacing && owner!=Loose && row.root==game && String.IsNullOrEmpty(row.owner))continue;
            // Older "package:<folder>" labels also conveyed no identity.
            if(replacing && owner==Loose && (row.owner==Loose || String.IsNullOrEmpty(row.owner) ||
                row.owner.StartsWith("package:",StringComparison.OrdinalIgnoreCase))){
                if(!File.Exists(row.path))continue;
                if(SameBytes(row.path,incoming.path)){
                    files.Remove(row.path);
                    continue;
                }
            }
            throw new IOException("安装路径冲突，本包未安装，原文件未覆盖。\n"+row.path+
                "\n清单归属："+row.owner+"\n本次安装："+owner);
        }
        if(!removeWork && files.Count==0)return kept;
        var made=new List<string>();
        var dirs=new List<string>();
        string temp=receipt+"."+Guid.NewGuid().ToString("N");
        try {
            if(!installed && Exists(receipt))Save(receipt,saved);
            foreach(var row in prior){
                if(row.key=="D")continue;
                bool replacing=files.ContainsKey(row.path);
                if(!replacing && !owned.Contains(row))continue;
                Check(row.path,row.root);
                if(File.Exists(row.path)){
                    if(Stamp(row.path)!=row.key){
                        if(!replacing)kept.Add(row.path);
                    } else {
                        string backup=row.path+"."+Guid.NewGuid().ToString("N");
                        File.Move(row.path,backup);
                        backups.Add(row.path,backup);
                    }
                }
                rows.Remove(row);
            }
            foreach(var pair in files){
                string dest=pair.Key;
                string root=pair.Value.root;
                Check(dest,root);
                Parents(Path.GetDirectoryName(dest),root,dirs,saved);
                if(Exists(dest)){
                    // A copied MIS loader with new timestamps must never chain to itself.
                    if(String.Equals(dest,proxy,StringComparison.OrdinalIgnoreCase) && File.Exists(dest) &&
                       !prior.Any(r=>r.key!="D" && String.Equals(r.path,proxy,StringComparison.OrdinalIgnoreCase))){
                        previous=Guid.NewGuid().ToString("N");
                        File.Move(dest,Previous);
                        saved.Add(dest,Previous);
                    } else Save(dest,saved);
                }
                using(var src=File.OpenRead(pair.Value.path))
                using(var output=new FileStream(dest,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
                    made.Add(dest);
                    src.CopyTo(output);
                }
                rows.Add(new Entry {key=Stamp(dest),root=root,path=dest,owner=owner});
            }
            using(var stream=new FileStream(temp,FileMode.CreateNew,FileAccess.Write,FileShare.None))
            using(var writer=new StreamWriter(stream)){
                made.Add(temp);
                writer.WriteLine("MIS\t2");
                if(previous!=null)writer.WriteLine("P\t"+previous);
                foreach(var row in rows){
                    if(row.key=="D" && !rows.Any(r=>r.key!="D" && Below(r.path,row.path)))continue;
                    writer.WriteLine(row.key+"\t"+(row.root==game?"G":"U")+
                        "\t"+Relative(row.path,row.root)+"\t"+row.owner);
                }
            }
            if(installed)File.Replace(temp,receipt,null);
            else File.Move(temp,receipt);
            installed=true;
        } catch {
            made.Reverse();
            foreach(string p in made)File.Delete(p);
            rows.Clear();
            rows.AddRange(prior);
            dirs.Reverse();
            foreach(string dir in dirs)RemoveEmpty(dir);
            foreach(var pair in saved.Reverse())Move(pair.Value,pair.Key);
            foreach(var backup in backups)File.Move(backup.Value,backup.Key);
            previous=oldProxy;
            throw;
        }
        foreach(string backup in backups.Values)File.Delete(backup);
        kept.AddRange(saved.Values);
        CleanDirectories();
        if(removeWork && previous==null && !rows.Any(r=>r.key!="D")){
            File.Delete(receipt);
            installed=false;
        }
        return kept;
    }

    void CleanDirectories() {
        foreach(var row in rows.Where(r=>r.key=="D").OrderByDescending(r=>r.path.Length)){
            Check(row.path,row.root);
            RemoveEmpty(row.path);
        }
        rows.RemoveAll(r=>r.key=="D" && !Directory.Exists(r.path));
    }

    public int Remove() {
        if(!installed)throw new IOException("没有本安装器的清单。");
        int kept=0;
        foreach(var row in rows.AsEnumerable().Reverse()){
            string path=row.path;
            Check(path,row.root);
            if(row.key=="D")continue;
            if(File.Exists(path)){
                if(Stamp(path)==row.key)File.Delete(path);
                else kept++;
            }
        }
        if(previous!=null && File.Exists(Previous)){
            Check(Previous,game);
            Check(Proxy,game);
            if(Exists(Proxy))Save(Proxy,new Dictionary<string,string>());
            File.Move(Previous,Proxy);
        }
        CleanDirectories();
        File.Delete(receipt);
        return kept;
    }
}
