#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <string>

namespace edw::net {
struct Pose {
    float x{},y{},z{},yaw{},phase{},motion{},run{},air{},crouch{},vy{};
    uint8_t body{},skin{};
};
struct Actor {
    Pose pose{},target{};
    uint64_t seen{};
};
class Game {
    struct Link;
    std::unique_ptr<Link> link;
    std::map<uint64_t,Actor> actors;
    std::string state;
public:
    Game();
    ~Game();
    std::string command(const std::string& action,const std::string& address="");
    void tick(Pose local,float elapsed);
    bool active() const {return bool(link);}
    const auto& players() const {return actors;}
    const auto& status() const {return state;}
};
}
