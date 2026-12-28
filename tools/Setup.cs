// SPDX-License-Identifier: MIT
using System;
using System.Diagnostics;
using System.IO;
using System.Threading;
using System.Windows.Forms;

static class Setup {
    [STAThread]
    static void Main() {
        Application.EnableVisualStyles();
        string root=Steam.Locate();
        using(var form=new Form { Text="MIS · Steam", Width=540, Height=218,
            StartPosition=FormStartPosition.CenterScreen, MaximizeBox=false,
            FormBorderStyle=FormBorderStyle.FixedDialog }) {
            var path=new TextBox { Left=16,Top=18,Width=363,ReadOnly=true,Text=root??"" };
            var browse=new Button { Left=386,Top=15,Width=120,Height=28,Text="选择游戏…" };
            var help=new Label { Left=16,Top=58,Width=490,Height=48,
                Text="请退出游戏和官方启动器。选择可信的已解压包根目录。不同包可以依次安装。\n已有同名文件不会覆盖。卸载将处理清单中所有包。" };
            var add=new Button { Left=16,Top=118,Width=155,Height=32,Text="安装解压包…" };
            var remove=new Button { Left=365,Top=118,Width=141,Height=32,Text="卸载全部" };
            form.Controls.AddRange(new Control[]{path,browse,help,add,remove});
            browse.Click+=(s,e)=>{
                using(var f=new OpenFileDialog { Filter="Stellaris|stellaris.exe",RestoreDirectory=true })
                    if(f.ShowDialog(form)==DialogResult.OK &&
                       String.Equals(Path.GetFileName(f.FileName),"stellaris.exe",StringComparison.OrdinalIgnoreCase))
                        path.Text=Path.GetDirectoryName(f.FileName);
            };
            add.Click+=(s,e)=>{
                using(var f=new FolderBrowserDialog { Description="请选择包含 game 或 documents 的解压目录",ShowNewFolderButton=false })
                    if(f.ShowDialog(form)==DialogResult.OK)Run(form,path.Text,f.SelectedPath);
            };
            remove.Click+=(s,e)=>{
                if(MessageBox.Show(form,"卸载该游戏目录清单中的全部文件？大小或时间有变化的文件会保留。",
                    "MIS",MessageBoxButtons.YesNo)==DialogResult.Yes)Run(form,path.Text,null);
            };
            Application.Run(form);
        }
    }

    static void Run(Form form,string game,string package) {
        try {
            bool first;
            using(var guard=new Mutex(false,@"Local\MIS.Steam.281990.Install",out first)) {
                if(!first)throw new IOException("已有安装或卸载正在进行。");
                foreach(var name in new[]{"stellaris","dowser","Paradox Launcher"})
                    if(Process.GetProcessesByName(name).Length!=0)throw new IOException("请完全退出游戏和官方启动器。");
                var files=new Install(game);
                if(package==null){
                    int kept=files.Remove();
                    MessageBox.Show(form,"卸载完成。保留已更改的文件数为 "+kept+"。","MIS");
                } else {
                    files.Copy(package);
                    MessageBox.Show(form,"安装完成。可继续安装其他包，或关闭此窗口后从 Steam 启动。","MIS");
                }
            }
        } catch(Exception ex) { MessageBox.Show(form,ex.Message,"未完成",MessageBoxButtons.OK,MessageBoxIcon.Warning); }
    }
}
