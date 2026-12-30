// SPDX-License-Identifier: MIT
// Windows Forms port of tools/launcher/steam.h (Steam KeyValues and app discovery).
#define TRACE
using System;
using System.Linq;
using System.IO;
using System.Text;
using System.Collections.Generic;
using Microsoft.Win32;
public sealed class Steam {
    readonly string s;
    int i;
    Steam(string path) { s=File.ReadAllText(path,new UTF8Encoding(false,true)); }
    void Space() {
        while(i<s.Length) {
            if(char.IsWhiteSpace(s[i])) {i++;continue;}
            if(i+1>=s.Length || s[i]!='/' || s[i+1]!='/') break;
            while(i<s.Length && s[i]!='\n') i++;
        }
    }
    string Token() {
        Space();
        if(s[i++]!='"') throw new InvalidDataException();
        var b=new StringBuilder();
        while(s[i]!='"') {
            char c=s[i++];
            if(c=='\\' && (s[i]=='\\'||s[i]=='"')) c=s[i++];
            if(c==0) throw new InvalidDataException();
            b.Append(c);
        }
        i++;return b.ToString();
    }
    Dictionary<string,object> Read(int depth) {
        if(depth>32)throw new InvalidDataException();
        var d=new Dictionary<string,object>(StringComparer.OrdinalIgnoreCase);
        while(true){
            Space();
            if(depth==0 && i==s.Length)return d;
            if(depth>0 && s[i]=='}'){i++;return d;}
            string key=Token();Space();
            if(s[i]=='{'){i++;d.Add(key,Read(depth+1));}
            else d.Add(key,Token());
        }
    }
    static Dictionary<string,object> Block(string path,string key) {
        return (Dictionary<string,object>)new Steam(path).Read(0)[key];
    }
    public static string Discover(IEnumerable<string> roots) {
        var libs=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var found=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach(var root in roots.Where(x=>!String.IsNullOrWhiteSpace(x))) {
            libs.Add(root);
            try {
                var vdf=Path.Combine(root,@"steamapps\libraryfolders.vdf");
                if(!File.Exists(vdf))continue;
                foreach(var pair in Block(vdf,"libraryfolders")){
                    if(pair.Key.Length==0||!pair.Key.All(char.IsDigit))continue;
                    var row=pair.Value as Dictionary<string,object>;
                    object value=pair.Value;
                    if(row!=null && !row.TryGetValue("path",out value))continue;
                    if(value is string)libs.Add((string)value);
                }
            } catch(Exception e){System.Diagnostics.Trace.WriteLine("Steam library list "+root+@"\steamapps\libraryfolders.vdf could not be read: "+e.GetType().Name);}
        }
        foreach(var lib in libs){
            try {
                if(!Path.IsPathRooted(lib))continue;
                var folder=Path.Combine(lib,"steamapps");
                var f=Path.Combine(folder,"appmanifest_281990.acf");
                if(!File.Exists(f))continue;
                var app=Block(f,"AppState");
                if((string)app["appid"]!="281990"||(string)app["StateFlags"]!="4")continue;
                var name=(string)app["installdir"];
                if(String.IsNullOrEmpty(name)||name!=Path.GetFileName(name)||name=="."||name=="..")continue;
                var game=Path.GetFullPath(Path.Combine(folder,"common",name));
                if(File.Exists(Path.Combine(game,"stellaris.exe")))found.Add(game);
            } catch(Exception e){System.Diagnostics.Trace.WriteLine("Steam manifest "+lib+@"\steamapps\appmanifest_281990.acf could not be read: "+e.GetType().Name);}
        }
        return found.Count==1?found.First():null;
    }
    public static string Locate() {
        try {
            var roots=new List<string>{Registry.GetValue(@"HKEY_CURRENT_USER\Software\Valve\Steam","SteamPath",null) as string};
            foreach(var view in new[]{RegistryView.Registry32,RegistryView.Registry64})
                using(var hive=RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,view))
                using(var key=hive.OpenSubKey(@"Software\Valve\Steam"))
                    if(key!=null) roots.Add(key.GetValue("InstallPath") as string);
            return Discover(roots);
        } catch(Exception){return null;}
    }
}
