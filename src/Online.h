#pragma once
#include <cstdint>
#include <map>
#include <deque>
#include <array>
#include <vector>
#include <memory>
#include <string>

namespace proof {struct Key;}
namespace edw::net {
struct Action {
    uint8_t evasion{},progress{},blend{},low{},left{},right{};
    // Each hand stores phase, charge, heading, pitch, hold time and flags.
    std::array<uint8_t,12> hands{};
};
static_assert(sizeof(Action)==18);
struct Bubble{uint64_t id;std::string text;float age;};
struct Pose {
    float x{},y{},z{},yaw{},phase{},motion{},run{},air{},crouch{},vy{};
    uint8_t body{},skin{};Action action{};
};
struct Cast {uint64_t id;float x,y,z,yaw,pitch,charge;int side;};
struct Actor {
    Pose pose{},target{};
    uint64_t seen{};
};
class Game {
    struct Account;
    std::unique_ptr<Account> account;
    uint64_t self=0;
    std::string tag,initialBag;
    std::array<float,3> spawn{};
    bool privileged=false;
    std::map<uint64_t,std::string> names;
    std::deque<Bubble> speech;
    std::deque<std::string> messages;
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
    std::array<std::array<float,10>,6> mobs{};
    bool receivedMobs=false;
    std::map<uint64_t,float> health;
    std::deque<std::pair<int,float>> hits;
    std::deque<int> defeated;
    int stage=0;
    void swing(float yaw,float pitch,float charge,bool spell,int side=1);
    void garments(const std::string& data);
    std::map<uint64_t,std::string> fabrics;
    void outfit(const std::string& model);
    void hands(int right,int left);
    std::map<uint64_t,std::string> outfits;
    std::map<uint64_t,std::pair<int,int>> equipment;
    std::deque<Cast> casts;
    const auto& roster()const{return names;}
    void vitals(float hp,float maximum,bool immune);
    Game();
    ~Game();
    std::string command(const std::string& action,const std::string& address="");
    void tick(Pose local,float elapsed);
    std::string login(const std::string& user,const std::string& password);
    bool useKey(const proof::Key&);
    void logout();
    void identify(std::string name){tag=std::move(name);}
    bool approve(const std::string& line);
    std::deque<std::string> approved;
    bool admin()const{return privileged;}
    bool sendText(const std::string& line);
    void inventory(const std::string& data);
    const auto& position()const{return spawn;}
    const auto& inventory()const{return initialBag;}
    const auto& bubbles()const{return speech;}
    uint64_t localId()const{return self;}
    std::string name(uint64_t id)const{return names.contains(id)?names.at(id):"Jugador";}
    auto takeChat(){auto out=std::move(messages);messages.clear();return out;}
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
