#pragma once
#include "DogStore.hpp"
#include "DeskRuntime.hpp"
#include <deque>
#include <cctype>

namespace dogstore {
// Like .catdesk, use only the name assigned to a local workshop session.
// A browser can save elsewhere. In that case importing the file is explicit.
struct Delivery {
	std::deque<catdesk::Delivery> sessions;
	Entry wearing;
	static std::wstring wornFile(){return Library::dir()+L"\\Wearing.json";}
	const Entry* lookup(const Library& lib,const std::string& id)const {
		if(id=="wearing"&&wearing.id==id)return &wearing;
		return lib.find(id);
	}
	void restore(const Library& lib) {
		std::wstring err;
		if(lib.inspect(wornFile(),wearing,err,true)&&!wearing.keyboard)wearing.id="wearing";
		else wearing={};
	}
	bool save(const Entry& entry) {
		if(!SkinLibrary::ensureDir(Library::dir())||entry.keyboard||entry.json.empty()||entry.json.size()>36*1024*1024)return false;
		auto name=wornFile(),temp=name+L"."+std::to_wstring(GetCurrentProcessId())+L".part";
		auto h=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
		if(h==INVALID_HANDLE_VALUE)return false;
		DWORD wrote=0;
		bool ok=WriteFile(h,entry.json.data(),DWORD(entry.json.size()),&wrote,nullptr)&&wrote==entry.json.size()&&FlushFileBuffers(h);
		CloseHandle(h);
		if(!ok||!MoveFileExW(temp.c_str(),name.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
			DeleteFileW(temp.c_str());return false;
		}
		wearing=entry;wearing.id="wearing";return true;
	}
	static std::wstring prepare(double now,catdesk::Delivery& d){
		d.start(now);
		if(d.folder.empty()||d.code.size()!=32)return {};
		return L"#catdog="+std::wstring(d.code.begin(),d.code.end());
	}
	void accept(catdesk::Delivery d){
		if(d.path.empty())return;
		if(sessions.size()>=4)sessions.pop_front();
		sessions.push_back(std::move(d));
	}
	// Download clients can reserve a name with a zero-length file or a
	// partial JSON prefix before their final write. Do not consume it.
	static bool finished(HANDLE h){
		LARGE_INTEGER pos{},size{};
		if(!GetFileSizeEx(h,&size)||size.QuadPart<=0)return false;
		char tail[256];
		const DWORD bytes=(DWORD)std::min<LONGLONG>(sizeof(tail),size.QuadPart);
		pos.QuadPart=-LONGLONG(bytes);
		DWORD got=0;
		if(!SetFilePointerEx(h,pos,nullptr,FILE_END)||!ReadFile(h,tail,bytes,&got,nullptr)||got!=bytes)return false;
		while(got>0&&std::isspace(static_cast<unsigned char>(tail[got-1])))--got;
		return got>0&&tail[got-1]=='}';
	}
	template<class Receive> void poll(double now,Receive receive){
		while(!sessions.empty()&&now>=sessions.front().until)sessions.pop_front();
		for(auto& d:sessions) {
			if(now<d.check||d.next>9999)continue;
			d.check=now+.85;
			// A user can cancel several Save As dialogs. Probe the next five
			// names plus three more offsets per poll, in order. Never list
			// Downloads or read files with a different session code.
			const int ahead=d.next+5+d.scan;
			d.scan=(d.scan+3)%60;
			bool pending=false;
			for(int j=0;j<8&&!pending;++j){
				const int i=j<5?d.next+j:ahead+j-5;
				if(i>9999)break;
				for(bool pin:{false,true}){
					const auto path=d.folder+(pin?L"\\DogPin-":L"\\DogWear-")+std::wstring(d.code.begin(),d.code.end())
						+L"-"+std::to_wstring(i)+L".sangou-dog-project.json";
					constexpr DWORD skip=FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_OFFLINE;
					DWORD attr=GetFileAttributesW(path.c_str());
					if(attr==INVALID_FILE_ATTRIBUTES||attr&skip)continue;
					auto h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
					BY_HANDLE_FILE_INFORMATION info{};
					if(h==INVALID_HANDLE_VALUE||!GetFileInformationByHandle(h,&info)||
					   (info.dwFileAttributes&skip)||!finished(h)){
						if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);
						// A blocked transfer delays its own tab only. Give it a
						// chance to finish before considering subsequent edits.
						pending=++d.retries<=3;
						break;
					}
					d.next=i+1;d.scan=d.retries=0;
					receive(path,pin);
					CloseHandle(h);
					return;
				}
			}
		}
	}
};
}
