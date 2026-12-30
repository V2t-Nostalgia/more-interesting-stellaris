// SPDX-License-Identifier: MPL-2.0
// Private presentation only. No result of label lookup can reach flight logic.
namespace caption11 {
static HWND label{};
static HFONT font{};
static unsigned displayed=~0u;
static std::filesystem::path source(){
 auto root=mis_private_user();
 return root ? std::filesystem::path(root)/L"logs"/L"game.log":std::filesystem::path{};
}
struct ScanLog {
 std::streamoff offset{};
 bool scanning=false,complete=false;
 std::vector<std::string> names;
 void update(std::istream& input){
  input.seekg(0,std::ios::end);
  auto end=input.tellg();
  if(end<0)return;
  if(end<offset)*this={};
  input.seekg(offset);
  std::string line;
  // A writer may still be appending the last UTF-8 line.
  while(std::getline(input,line)&&!input.eof()){
   offset=input.tellg();
   if(line.find("Log effect, common/scripted_effects/helm.txt:")==line.npos)continue;
   constexpr std::string_view prefix=". mis_helm.";
   auto pos=line.find(prefix);
   if(pos==line.npos)continue;
   std::string_view part(line);
   part.remove_prefix(pos+prefix.size());
   if(part.ends_with('\r'))part.remove_suffix(1);
   if(part=="begin"){scanning=true;complete=false;names.clear();}
   else if(scanning&&part.starts_with("caption:"))names.emplace_back(part.substr(8));
   else if(scanning&&part=="end"){scanning=false;complete=true;}
  }
 }
};
static std::wstring name(unsigned dest){
 static ScanLog log;
 std::ifstream input(source(),std::ios::binary);
 if(!input)return {};
 log.update(input);
 if(!log.complete)return {};
 auto& names=log.names;
 size_t i=0,index=names.size();
 for(auto e:lane::routes)if(e.allowed){if(e.to==dest)index=i;++i;}
 if(i!=names.size()||index>=i)return {};
 auto& v=names[index];
 if(v.empty()||v.find_first_of("\r\n\t")!=v.npos)return {};
 auto n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,v.data(),int(v.size()),nullptr,0);
 if(n<=0)return {};
 std::wstring out(n,0);
 MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,v.data(),int(v.size()),out.data(),n);
 return out;
}
static void hide(){
 if(label){DestroyWindow(label);label=nullptr;DeleteObject(font);font=nullptr;Log("N11 hide %llu",GetTickCount64());}
 displayed=~0u;
}
struct Frame{
 HWND host;bool keep=false;
 ~Frame(){if(!keep)hide();}
 void show(unsigned dest,double fraction){
  if(!host||!IsWindowVisible(host)||IsIconic(host))return;
  RECT r{};if(!GetClientRect(host,&r))return;
  int h=r.bottom/14,w=r.right/3;
  POINT p{(r.right-w)/2,h};if(!ClientToScreen(host,&p))return;
  if(displayed!=dest){
   hide();auto text=name(dest);
   if(text.empty()){Log("N11 unresolved %u",dest);return;}
   auto title=L"➜  "+text+L"    ·    A / D";
   label=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_LAYERED|WS_EX_TOOLWINDOW,
     L"STATIC",title.c_str(),WS_POPUP|SS_CENTER|SS_CENTERIMAGE|SS_NOPREFIX,
     p.x,p.y,w,h,host,nullptr,GetModuleHandleW(nullptr),nullptr);
   if(!label)return;
   NONCLIENTMETRICSW metrics{sizeof(metrics)};
   if(SystemParametersInfoW(SPI_GETNONCLIENTMETRICS,sizeof(metrics),&metrics,0)){
    metrics.lfMessageFont.lfHeight=-h/2;
    font=CreateFontIndirectW(&metrics.lfMessageFont);
   }
   if(font)SendMessageW(label,WM_SETFONT,WPARAM(font),TRUE);
   displayed=dest;
   Log("N11 label %llu %u",GetTickCount64(),dest);
  }
  BYTE a=BYTE(std::lround(255*fraction));
  if(!SetLayeredWindowAttributes(label,0,a,LWA_ALPHA))return;
  keep=SetWindowPos(label,HWND_TOP,p.x,p.y,w,h,SWP_NOACTIVATE|SWP_SHOWWINDOW)!=0;
  Log("N11 fade %llu %u %u %d",GetTickCount64(),dest,unsigned(a),int(keep));
 }
};
}
