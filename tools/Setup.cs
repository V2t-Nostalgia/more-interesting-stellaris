// SPDX-License-Identifier: MIT
using System;
using System.Diagnostics;
using System.IO;
using System.Threading;
using System.Windows.Forms;

static class Setup {
    [STAThread]
    static void Main(string[] args) {
        Application.EnableVisualStyles();
        string root=null,package=null,working=null;
        foreach(string arg in args){
            if(arg.StartsWith("-gamedir=",StringComparison.OrdinalIgnoreCase))root=arg.Substring(9);
            if(arg.StartsWith("-workingdir=",StringComparison.OrdinalIgnoreCase))working=arg.Substring(12);
            if(arg.StartsWith("-package=",StringComparison.OrdinalIgnoreCase))package=arg.Substring(9);
        }
        if(root==null)root=Steam.Locate();
        using(var form=new Form { Text="MIS · Steam", Width=540, Height=328,
            StartPosition=FormStartPosition.CenterScreen, MaximizeBox=false,
            FormBorderStyle=FormBorderStyle.FixedDialog }) {
            var path=new TextBox { Left=16,Top=18,Width=363,ReadOnly=true,Text=root??"" };
            var browse=new Button { Left=386,Top=15,Width=120,Height=28,Text="选择游戏…" };
            string option;
            try {
                option=Install.Option(args);
                if(option.Length>0 && !String.IsNullOrEmpty(working))
                    option=Path.GetFullPath(Path.Combine(working,option));
            }
            catch(IOException ex){ MessageBox.Show(ex.Message,"未完成"); return; }
            var hint=new Label { Left=16,Top=54,Width=490,Height=22,
                Text="用户目录（留空使用系统文档，相对路径从游戏目录展开）" };
            var user=new TextBox { Left=16,Top=78,Width=483,Text=option };
            var help=new Label { Left=16,Top=116,Width=490,Height=48,
                Text="请退出游戏和官方启动器。选择可信的已解压包根目录。不同包可以依次安装。\n升级会清理本包撤销且未改动的文件。卸载作品时请选择该作品的解压目录。" };
            var label=new Label { Left=16,Top=178,Width=75,Text="解压目录" };
            var source=new TextBox { Left=92,Top=175,Width=407,Text=package??"" };
            var add=new Button { Left=16,Top=226,Width=155,Height=32,Text="安装或升级…" };
            var withdraw=new Button { Left=190,Top=226,Width=155,Height=32,Text="卸载作品…" };
            var remove=new Button { Left=365,Top=226,Width=141,Height=32,Text="卸载全部" };
            form.Controls.AddRange(new Control[]{path,browse,hint,user,help,label,source,add,withdraw,remove});
            browse.Click+=(s,e)=>{
                using(var f=new OpenFileDialog { Filter="Stellaris|stellaris.exe",RestoreDirectory=true })
                    if(f.ShowDialog(form)==DialogResult.OK &&
                       String.Equals(Path.GetFileName(f.FileName),"stellaris.exe",StringComparison.OrdinalIgnoreCase))
                        path.Text=Path.GetDirectoryName(f.FileName);
            };
            Action<bool> choose=uninstall=>{
                string selected=source.Text;
                if(selected.Length==0){
                    using(var f=new FolderBrowserDialog { Description="请选择包含 game 或 documents 的解压目录",ShowNewFolderButton=false }){
                        if(f.ShowDialog(form)!=DialogResult.OK)return;
                        selected=f.SelectedPath;
                    }
                }
                if(uninstall && MessageBox.Show(form,"卸载此解压包对应的作品？已改动的文件会保留。\n"+selected,
                    "MIS",MessageBoxButtons.YesNo)!=DialogResult.Yes)return;
                Run(form,path.Text,user.Text,selected,uninstall);
            };
            add.Click+=(s,e)=>choose(false);
            withdraw.Click+=(s,e)=>choose(true);
            remove.Click+=(s,e)=>{
                if(MessageBox.Show(form,"卸载该游戏目录清单中的全部文件？大小或时间有变化的文件会保留。",
                    "MIS",MessageBoxButtons.YesNo)==DialogResult.Yes)Run(form,path.Text,user.Text,null);
            };
            Application.Run(form);
        }
    }

    static void Run(Form form,string game,string option,string package,bool uninstall=false) {
        try {
            bool first;
            using(var guard=new Mutex(false,@"Local\MIS.Steam.281990.Install",out first)) {
                if(!first)throw new IOException("已有安装或卸载正在进行。");
                foreach(var name in new[]{"stellaris","dowser","Paradox Launcher"})
                    if(Process.GetProcessesByName(name).Length!=0)throw new IOException("请完全退出游戏和官方启动器。");
                var files=Install.Open(game,option);
                if(package==null){
                    int kept=files.Remove();
                    MessageBox.Show(form,"卸载完成。保留已更改的文件数为 "+kept+"。","MIS");
                } else {
                    var kept=uninstall?files.RemoveWork(package):files.Copy(package);
                    string result=files.Locations+
                        (kept.Count==0?"":"\n以下旧文件已保留或备份到：\n"+String.Join("\n",kept))+
                        (uninstall?"":"\n可继续安装其他包，或关闭此窗口后从 Steam 启动。");
                    using(var done=new Form {Text=uninstall?"MIS · 作品卸载完成":"MIS · 安装完成",Width=760,Height=350,
                        StartPosition=FormStartPosition.CenterParent}){
                        var ok=new Button {Text="确定",Dock=DockStyle.Bottom,Height=36,DialogResult=DialogResult.OK};
                        done.Controls.Add(new TextBox {Multiline=true,ReadOnly=true,Dock=DockStyle.Fill,
                            ScrollBars=ScrollBars.Vertical,Text=result.Replace("\n",Environment.NewLine)});
                        done.Controls.Add(ok);
                        done.AcceptButton=ok;
                        done.ShowDialog(form);
                    }
                }
            }
        } catch(Exception ex) { MessageBox.Show(form,ex.Message,"未完成",MessageBoxButtons.OK,MessageBoxIcon.Warning); }
    }
}
