#pragma once
#include <cstdint>
#include <map>
#include "RemoteState.h"
#include "Fixtures.h"
#include "ContentPacks.h"
#include "WorldJournal.h"
#include <deque>
#include <array>
#include <vector>
#include <memory>
#include <string>
#include <string_view>

namespace proof {struct Key;}
namespace edw::net {
// -2 querying, -1 no response, otherwise measured milliseconds.
int serverLatency(const std::string& address);
struct Action {
    uint8_t evasion{},progress{},blend{},low{},left{},right{};
    // Each hand stores phase, charge, heading, pitch, hold time and flags.
    std::array<uint8_t,12> hands{};
};
static_assert(sizeof(Action)==18);
struct Bubble{uint64_t id;std::string text;float age;};
struct Pose {
    float x{},y{},z{},yaw{},phase{},motion{},run{},air{},crouch{},vy{};
    uint8_t body{},skin{};Action action{};float lookOffset{},lookPitch{};
};
struct Actor {
    Pose pose{},target{};
    uint64_t seen{};
};
class Game : public RemoteState {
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
    WorldJournal<TerrainEdit> edits;
public:
    std::map<uint64_t,unsigned> latency;
    fixtures::Layout layout;
    bool layoutChanged=false;
    int placementReply=0;
    std::map<uint64_t,float> fighting;
    std::array<float,6> mobFight{};
    void placeFixture(const fixtures::Unit& u);
    void moveFixture(const fixtures::Unit& u);
    void removeFixture(uint64_t id);
    packs::Profile content;
    std::string scope,dress,sewn;
    std::array<std::array<float,10>,6> mobs{};
    bool receivedMobs=false;
    std::deque<std::pair<int,float>> hits;
    std::deque<int> defeated;
    int stage=0;
    void shoot(float yaw,float pitch,float tension,int side,bool combat,float height);
    void swing(float yaw,float pitch,float charge,bool spell,int side=1,bool peaceful=false);
    bool publish(std::string_view key,const std::string& payload);
    void garments(const std::string& data);
    void outfit(const std::string& model);
    void hands(int right,int left);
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
    double sunOffset=0;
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
    const auto& terrainEdits() const {return edits.entries();}
    bool carve(float x,float y,float z,float radius);
    bool rejected(){bool b=denied;denied=false;return b;}
    bool active() const {return bool(link);}
    const auto& players() const {return actors;}
    const auto& status() const {return state;}
};
}
