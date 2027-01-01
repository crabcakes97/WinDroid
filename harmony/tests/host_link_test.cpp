#include "../native/host_link.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <sys/socket.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstdlib>
using cronch::HostLink;
static void send_fd(int s,int fd,const char* data){
    iovec io{const_cast<char*>(data),strlen(data)};alignas(cmsghdr) char c[CMSG_SPACE(sizeof(int))]{};
    msghdr m{};m.msg_iov=&io;m.msg_iovlen=1;m.msg_control=c;m.msg_controllen=sizeof c;
    auto* h=CMSG_FIRSTHDR(&m);h->cmsg_level=SOL_SOCKET;h->cmsg_type=SCM_RIGHTS;h->cmsg_len=CMSG_LEN(sizeof(int));memcpy(CMSG_DATA(h),&fd,sizeof fd);
    assert(sendmsg(s,&m,0)==(ssize_t)strlen(data));
}
static void send_text(int s,const char* data){assert(send(s,data,strlen(data),0)==(ssize_t)strlen(data));}
static int file(){char path[]="/tmp/cronch-frame-XXXXXX";int f=mkstemp(path);assert(f>=0);unlink(path);return f;}
int main(){
    int s[2];assert(socketpair(AF_UNIX,SOCK_STREAM,0,s)==0);HostLink link;assert(link.attach_socket(s[0]));
    int fd=file();unsigned char data[48]{};for(int i=0;i<8;i++)data[16+i]=i+1;for(int i=0;i<8;i++)data[32+i]=i+9;
    assert(write(fd,data,sizeof data)==sizeof data);
    send_fd(s[1],fd,"f 2 2 16 16\n");assert(link.receive());assert(link.dirty());
    std::vector<uint8_t> out;assert(link.copy_bgra(out)&&out.size()==16&&out[0]==1&&out[8]==9&&out[15]==16);
    assert(!link.copy_bgra(out));
    send_text(s[1],"d 0 0 1 1\nd 1 1 1 1\n");assert(link.receive());assert(link.damage().w==2&&link.damage().h==2);
    assert(link.send_size(1080,1920));char cmd[100]{};auto n=recv(s[1],cmd,sizeof cmd,0);assert(std::string(cmd,n)=="z 1080 1920\n");
    assert(link.touch(100,{{0,'d',0,1}}));n=recv(s[1],cmd,sizeof cmd,0);assert(std::string(cmd,n)=="T 100 1 0 d 0 1\n");
    assert(!link.touch(100,{{0,'m',8,8}}));assert(!link.send_size(0,5));assert(!link.send_line("x\nX"));
    send_text(s[1],"x 0\n");assert(link.receive()&&link.ended());link.close();close(s[1]);
    assert(socketpair(AF_UNIX,SOCK_STREAM,0,s)==0);assert(link.attach_socket(s[0]));
    send_fd(s[1],fd,"f 4096 4096 16384 0\n");assert(!link.receive()&&link.error()=="frame backing file too short");
    close(s[1]);close(fd);
    assert(socketpair(AF_UNIX,SOCK_STREAM,0,s)==0);assert(link.attach_socket(s[0]));
    send_text(s[1],"f 2 2 8 0\n");assert(!link.receive()&&link.error()=="invalid frame descriptor or dimensions");close(s[1]);
    std::cout<<"PASS: frame fd, stride, coalesced damage, sizing, touch, shutdown, short and missing descriptor\n";
}
