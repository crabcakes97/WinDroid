#include "capabilities.hpp"
#include <cstdint>
#include <sys/mman.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sstream>
#include <cstring>
#include <cerrno>
#if defined(__linux__) && __has_include(<linux/seccomp.h>)
#include <linux/seccomp.h>
#include <sys/syscall.h>
#endif
namespace cronch {
std::string capabilities() {
    std::ostringstream s;
#if defined(__aarch64__)
    s<<"ARM64: yes";
#else
    s<<"ARM64: no (host build)";
#endif
    long page=sysconf(_SC_PAGESIZE);
    s<<"\nMemory page bytes: "<<page<<(page==4096?" (matches PocketNT)":" (not a supported guest configuration)");
    bool mapping=false;
    if(page>0) {
        void* p=mmap(nullptr,size_t(page),PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
        if(p!=MAP_FAILED){std::memset(p,0,size_t(page)); mapping=true;munmap(p,size_t(page));}
    }
    s<<"\nAnonymous RW mapping: "<<(mapping?"available":"unavailable");
    int fds[2];bool sockets=socketpair(AF_UNIX,SOCK_STREAM,0,fds)==0;
    if(sockets){::close(fds[0]);::close(fds[1]);}
    s<<"\nLocal stream sockets: "<<(sockets?"available":"unavailable");
#if defined(SYS_seccomp) && defined(SECCOMP_GET_ACTION_AVAIL) && defined(SECCOMP_RET_TRAP)
    // Read-only feature query. Does not install or modify the application's sandbox filter.
    uint32_t action=SECCOMP_RET_TRAP; errno=0;
    auto status=syscall(SYS_seccomp,SECCOMP_GET_ACTION_AVAIL,0,&action);
    s<<"\nLinux seccomp TRAP query: "<<(status==0?"available":"unavailable")<<" (not proof of guest execution)";
#else
    s<<"\nLinux seccomp TRAP query: SDK ABI not exposed";
#endif
    s<<"\nWindows guest: not started. No guest binary is loaded.";
    return s.str();
}
}
