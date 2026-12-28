// SPDX-License-Identifier: MIT
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;

sealed class Install {
    readonly string game,docs,user,receipt;
    readonly List<string> rows=new List<string>();
    readonly bool installed;

    static bool Exists(string path) {
        try {
            if((File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)
                throw new IOException("不能使用链接或重定向路径\n"+path);
            return true;
        } catch(FileNotFoundException){return false;}
          catch(DirectoryNotFoundException){return false;}
    }

    static bool Below(string path,string root) {
        return path.StartsWith(root.TrimEnd('\\')+"\\",StringComparison.OrdinalIgnoreCase);
    }

    void Check(string path) {
        if(Path.GetFullPath(path)!=path || path.IndexOf(':',2)>=0 ||
           path.Equals(receipt,StringComparison.OrdinalIgnoreCase) ||
           !(Below(path,game)||Below(path,user)))
            throw new IOException("无效目标路径\n"+path);
        for(string d=path;d!=null;d=Path.GetDirectoryName(d))Exists(d);
    }

    public Install(string root) {
        if(String.IsNullOrEmpty(root)||!File.Exists(Path.Combine(root,"stellaris.exe")))
            throw new IOException("请选择 Steam 库中群星的 stellaris.exe。");
        game=Path.GetFullPath(root);
        docs=Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments);
        if(!Directory.Exists(docs))throw new IOException("无法定位系统文档目录。");
        user=Path.Combine(docs,"Paradox Interactive","Stellaris");
        receipt=Path.Combine(game,"MIS.install");
        for(string d=game;d!=null;d=Path.GetDirectoryName(d))Exists(d);
        installed=Exists(receipt);
        string header="MIS\t"+game+"\t"+user;
        if(!installed){rows.Add(header);return;}
        rows.AddRange(File.ReadAllLines(receipt));
        if(rows.Count==0||rows[0]!=header)throw new IOException("清单不匹配，请核对安装和文档目录。");
        foreach(string row in rows.Skip(1)){
            int split=row.IndexOf('\t');
            if(split<=0)throw new IOException("安装清单损坏。");
            var key=row.Substring(0,split);
            if(key!="D" && !System.Text.RegularExpressions.Regex.IsMatch(key,@"^\d+ \d+ \d+$"))
                throw new IOException("安装清单损坏。");
            string path=row.Substring(split+1);
            if(row.StartsWith("D\t")&&(path==user||path==Path.GetDirectoryName(user))){
                for(string d=path;d!=null;d=Path.GetDirectoryName(d))Exists(d);
            } else Check(path);
        }
    }

    // Never follow a link in the supplied tree. Nothing from the package is run.
    void Plan(string source,string target,Dictionary<string,string> files) {
        if(!Exists(source))return;
        foreach(string p in Directory.EnumerateFileSystemEntries(source)){
            string dest=Path.Combine(target,Path.GetFileName(p));
            Check(dest);
            if(!Exists(p))throw new IOException("源文件已变更\n"+p);
            if(Directory.Exists(p))Plan(p,dest,files);
            else {
                if(Exists(dest))throw new IOException("已有同名文件或目录，未覆盖\n"+dest);
                files.Add(dest,p);
            }
        }
    }

    void Parents(string dir,List<string> created) {
        if(dir==docs||dir==game||Exists(dir))return;
        Parents(Path.GetDirectoryName(dir),created);
        Directory.CreateDirectory(dir);
        created.Add(dir);
        rows.Add("D\t"+dir);
    }

    static string Stamp(string path) {
        var f=new FileInfo(path);
        return f.Length+" "+f.CreationTimeUtc.Ticks+" "+f.LastWriteTimeUtc.Ticks+"\t"+path;
    }

    static void RemoveEmpty(string dir) {
        if(Directory.Exists(dir)&&!Directory.EnumerateFileSystemEntries(dir).Any())
            Directory.Delete(dir,false);
    }

    public void Copy(string package) {
        var files=new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
        if(!Exists(package))throw new IOException("找不到解压包。");
        Plan(Path.Combine(package,"game"),game,files);
        Plan(Path.Combine(package,"documents"),user,files);
        if(files.Count==0)throw new IOException("请选择含 game 或 documents 文件的解压目录。");
        var made=new List<string>();
        var dirs=new List<string>();
        string temp=receipt+"."+Guid.NewGuid().ToString("N");
        try {
            foreach(var pair in files){
                string dest=pair.Key;
                Parents(Path.GetDirectoryName(dest),dirs);
                using(var src=File.OpenRead(pair.Value))
                using(var output=new FileStream(dest,FileMode.CreateNew,FileAccess.Write,FileShare.None)){
                    made.Add(dest);
                    src.CopyTo(output);
                }
                rows.Add(Stamp(dest));
            }
            using(var stream=new FileStream(temp,FileMode.CreateNew,FileAccess.Write,FileShare.None))
            using(var writer=new StreamWriter(stream)){
                made.Add(temp);
                foreach(string line in rows)writer.WriteLine(line);
            }
            if(installed)File.Replace(temp,receipt,null);
            else File.Move(temp,receipt);
        } catch {
            made.Reverse();
            foreach(string p in made)File.Delete(p);
            dirs.Reverse();
            foreach(string dir in dirs)RemoveEmpty(dir);
            throw;
        }
    }

    public int Remove() {
        if(!installed)throw new IOException("没有本安装器的清单。");
        int kept=0;
        foreach(string row in rows.Skip(1).Reverse()){
            string path=row.Substring(row.IndexOf('\t')+1);
            if(row.StartsWith("D\t"))RemoveEmpty(path);
            else if(File.Exists(path)){
                if(Stamp(path)==row)File.Delete(path);
                else kept++;
            }
        }
        File.Delete(receipt);
        return kept;
    }
}
