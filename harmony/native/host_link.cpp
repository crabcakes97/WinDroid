#include "host_link.hpp"
#include <algorithm>
#include <cerrno>
#include <cstring>
#include <sstream>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstddef>

namespace cronch {
static constexpr uint32_t kMaxDim=4096, kMaxStride=4096*4+4096;
static constexpr size_t kMaxMap=96*1024*1024, kMaxLine=16384;
static void release(int& fd) { if(fd>=0) ::close(fd); fd=-1; }
HostLink::~HostLink(){close();}
void HostLink::unmap(){if(memory_) ::munmap(const_cast<uint8_t*>(memory_),mapped_);memory_=nullptr;mapped_=0;geom_={};dirty_=false;}
void HostLink::close(){release(pending_);release(socket_);unmap();line_.clear();}
bool HostLink::attach_socket(int fd){
    if(fd<0)return false;
    close();socket_=fd;ended_=false;error_.clear();
    if(::fcntl(fd,F_SETFD,FD_CLOEXEC)<0){error_="close-on-exec failed";close();return false;}
    return true;
}
bool HostLink::connect_abstract(const std::string& name){
    sockaddr_un a{}; a.sun_family=AF_UNIX;
    if(name.empty() || name.size()>=sizeof(a.sun_path)-1 || name.find('\0')!=std::string::npos){error_="invalid session";return false;}
    std::memcpy(a.sun_path+1,name.data(),name.size());
    int fd=::socket(AF_UNIX,SOCK_STREAM,0);
    if(fd<0){error_="socket unavailable";return false;}
    if(::connect(fd,reinterpret_cast<sockaddr*>(&a),offsetof(sockaddr_un,sun_path)+1+name.size())!=0){
        ::close(fd);error_="session connection refused";return false;
    }
#if defined(SO_PEERCRED)
    struct ucred peer{}; socklen_t len=sizeof(peer);
    if(::getsockopt(fd,SOL_SOCKET,SO_PEERCRED,&peer,&len)!=0 || peer.uid!=::getuid()){::close(fd);error_="unexpected session peer";return false;}
#else
    ::close(fd);error_="same-UID socket peer verification unavailable";return false;
#endif
    return attach_socket(fd);
}
bool HostLink::consume(const std::string& s,int fd){
    if(s.rfind("f ",0)==0){
        std::istringstream in(s.substr(2));uint64_t w,h,stride,header;std::string extra;
        if(fd<0 || !(in>>w>>h>>stride>>header) || (in>>extra) || !w || !h || w>kMaxDim || h>kMaxDim ||
            stride<w*4 || stride>kMaxStride || header>4096 || header+stride*h>kMaxMap){
            release(fd);error_="invalid frame descriptor or dimensions";return false;
        }
        size_t length=static_cast<size_t>(header+stride*h);struct stat st{};
        if(::fstat(fd,&st)!=0 || !S_ISREG(st.st_mode) || st.st_size<0 || uint64_t(st.st_size)<length){
            release(fd);error_="frame backing file too short";return false;
        }
        void* p=::mmap(nullptr,length,PROT_READ,MAP_SHARED,fd,0);release(fd);
        if(p==MAP_FAILED){error_="frame mmap failed";return false;}
        unmap();memory_=static_cast<const uint8_t*>(p);mapped_=length;
        geom_={uint32_t(w),uint32_t(h),uint32_t(stride),uint32_t(header)};
        damage_={0,0,geom_.width,geom_.height};dirty_=true;return true;
    }
    // No camera, microphone, sound or media capabilities at this first port stage.
    release(fd);
    if(s.rfind("d ",0)==0){
        std::istringstream in(s.substr(2));int64_t x,y,w,h;std::string extra;
        if(!(in>>x>>y>>w>>h) || (in>>extra) || !memory_ || x<0 || y<0 || w<=0 || h<=0 ||
            x>=geom_.width || y>=geom_.height || w>kMaxDim || h>kMaxDim) {error_="invalid damage";return false;}
        uint32_t x2=uint32_t(std::min<int64_t>(x+w,geom_.width)),y2=uint32_t(std::min<int64_t>(y+h,geom_.height));
        if(dirty_){
            x2=std::max(x2,damage_.x+damage_.w);y2=std::max(y2,damage_.y+damage_.h);
            x=std::min<int64_t>(x,damage_.x);y=std::min<int64_t>(y,damage_.y);
        }
        damage_={uint32_t(x),uint32_t(y),x2-uint32_t(x),y2-uint32_t(y)};dirty_=true;
    }else if(s=="x 0" || s=="x 1") ended_=true;
    return true;
}
bool HostLink::receive(){
    if(socket_<0){error_="not connected";return false;}
    // Descriptor-bearing messages use the exact upstream sendmsg(line+"\n") convention.
    // Read once per call so the worker can coalesce damage updates.
    char buf[8192];alignas(cmsghdr) char ctl[CMSG_SPACE(sizeof(int)*8)]{};
    iovec io{buf,sizeof buf};msghdr msg{};msg.msg_iov=&io;msg.msg_iovlen=1;msg.msg_control=ctl;msg.msg_controllen=sizeof ctl;
    ssize_t n;do{n=::recvmsg(socket_,&msg,0);}while(n<0&&errno==EINTR);
    if(n<=0){error_="session disconnected";close();return false;}
    int fresh=-1;unsigned count=0;
    for(cmsghdr* c=CMSG_FIRSTHDR(&msg);c;c=CMSG_NXTHDR(&msg,c)){
        if(c->cmsg_level==SOL_SOCKET&&c->cmsg_type==SCM_RIGHTS&&c->cmsg_len>=CMSG_LEN(0)){
            const size_t len=(c->cmsg_len-CMSG_LEN(0))/sizeof(int);
            for(size_t i=0;i<len;i++){int fd;std::memcpy(&fd,CMSG_DATA(c)+i*sizeof(int),sizeof fd);count++;
                if(count==1 && ::fcntl(fd,F_SETFD,FD_CLOEXEC)==0)fresh=fd;else ::close(fd);}
        }
    }
    if(count>1 || (count==1 && fresh<0) || (msg.msg_flags&MSG_CTRUNC) || (pending_>=0&&fresh>=0)){release(fresh);error_="ambiguous or truncated descriptors";close();return false;}
    for(ssize_t i=0;i<n;i++){
        if(buf[i]!='\n'){if(line_.size()>=kMaxLine){release(fresh);error_="session line too long";close();return false;}line_+=buf[i];continue;}
        int descriptor=-1;
        if(pending_>=0){descriptor=pending_;pending_=-1;}
        else if(i==n-1){descriptor=fresh;fresh=-1;}
        if(!consume(line_,descriptor)){release(fresh);close();return false;}
        line_.clear();
    }
    if(fresh>=0){if(line_.empty()){release(fresh);error_="descriptor not attached to a line";close();return false;}pending_=fresh;}
    return true;
}
bool HostLink::copy_bgra(std::vector<uint8_t>& out){
    if(!memory_||!dirty_)return false;
    out.resize(size_t(geom_.width)*geom_.height*4);
    for(uint32_t y=0;y<geom_.height;y++) std::memcpy(out.data()+size_t(y)*geom_.width*4,memory_+geom_.header+size_t(y)*geom_.stride,size_t(geom_.width)*4);
    dirty_=false;return true;
}
bool HostLink::send_line(const std::string& s){
    if(socket_<0 || s.empty() || s.size()>kMaxLine || s.find('\n')!=std::string::npos || s.find('\0')!=std::string::npos)return false;
    std::string line=s+"\n";size_t sent=0;
    while(sent<line.size()){
        ssize_t n=::send(socket_,line.data()+sent,line.size()-sent,MSG_NOSIGNAL);
        if(n<0&&errno==EINTR)continue;
        if(n<=0)return false;
        sent+=size_t(n);
    }return true;
}
bool HostLink::send_size(uint32_t w,uint32_t h){if(w>kMaxDim||h>kMaxDim||(w==0)!=(h==0))return false;return send_line("z "+std::to_string(w)+" "+std::to_string(h));}
bool HostLink::touch(uint64_t ms,const std::vector<Finger>& f){
    if(f.size()>10)return false;
    std::string s="T "+std::to_string(ms)+" "+std::to_string(f.size());
    for(const auto& a:f){
        if(a.x>=geom_.width||a.y>=geom_.height||!std::strchr("dmuc",a.state) || !a.state||a.id>65535)return false;
        s+=" "+std::to_string(a.id)+" "+std::string(1,a.state)+" "+std::to_string(a.x)+" "+std::to_string(a.y);
    }return send_line(s);
}
bool HostLink::shutdown_guest(){return send_line("X");}
}
