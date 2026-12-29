#pragma once
#include <cstdint>
#include <map>
#include <array>
#include <vector>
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
    bool synced=false,denied=false;
    uint32_t worldSeed=0;
    std::string serverName;
    unsigned limit=0;
    std::vector<std::array<float,4>> edits;
public:
    Game();
    ~Game();
    std::string command(const std::string& action,const std::string& address="");
    void tick(Pose local,float elapsed);
    bool ready() const {return synced;}
    uint32_t seed() const {return worldSeed;}
    const auto& terrainEdits() const {return edits;}
    bool carve(float x,float y,float z,float radius);
    bool rejected(){bool b=denied;denied=false;return b;}
    bool active() const {return bool(link);}
    const auto& players() const {return actors;}
    const auto& status() const {return state;}
};
}
