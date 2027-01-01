// HarmonyOS host bridge for WinDroid's original pocketnt session protocol.
// No guest image, executable loading, or sandbox changes are done here.
#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace cronch {
struct Geometry { uint32_t width=0,height=0,stride=0,header=0; };
struct Damage { uint32_t x=0,y=0,w=0,h=0; };
struct Finger { uint32_t id; char state; uint32_t x,y; };
class HostLink {
    int socket_=-1, pending_=-1;
    const uint8_t* memory_=nullptr;
    size_t mapped_=0;
    Geometry geom_{};
    Damage damage_{};
    std::string line_, error_;
    bool ended_=false, dirty_=false;
    bool consume(const std::string&,int);
    void unmap();
public:
    HostLink()=default;
    ~HostLink();
    HostLink(const HostLink&)=delete;
    HostLink& operator=(const HostLink&)=delete;
    bool connect_abstract(const std::string&);
    bool attach_socket(int fd); // ownership transferred, for same-process/protocol fixtures
    void close();
    bool receive(); // blocking; invoke on native worker, never ArkUI thread
    bool send_size(uint32_t w,uint32_t h);
    bool touch(uint64_t ms,const std::vector<Finger>&);
    bool shutdown_guest();
    bool send_line(const std::string&);
    Geometry geometry() const { return geom_; }
    Damage damage() const { return damage_; }
    bool ended() const { return ended_; }
    bool dirty() const { return dirty_; }
    const std::string& error() const { return error_; }
    bool copy_bgra(std::vector<uint8_t>&); // stride removed, no untrusted descriptor writes
};
}
