#include<vector>
#include<queue>
#include<cstdint>
#include<gamengine.h>
using namespace std;

struct threat{
    int row;
    float score;
};
struct MaxThreatCompare{
    bool operator()(const threat &a, const threat &b) const {
        return a.score < b.score; // max-heap based on score
    }
};
struct Roomevent{
    uint32_t room_id;
    uint64_t due_ms;
};

struct mindueCompare{
    bool operator()(const Roomevent &a, const Roomevent &b) const {
        return a.due_ms > b.due_ms; // min-heap based on due_ms
    }
};
class priority{
    priority_queue<threat, vector<threat>, MaxThreatCompare> threatQueue;
    priority_queue<Roomevent, vector<Roomevent>, mindueCompare> dueQueue;
public:
    // recores ALL lanes  based on zombies
    void updatelanethreat(GameEngine &engine){
        while(!threatQueue.empty()) threatQueue.pop();
        for(int i=0;i<GRID_ROWS;i++){
            float score=0;
            DLLNode<Zombie>* curr = engine.zombieLanes[i].getHead();
            while(curr!=nullptr){
                Zombie &z =curr->data;
                float distance_factor= GRID_COLS-z.x;
                if(distance_factor<0.0f) distance_factor=0.0f;
                score+=static_cast<float>(z.hp)*(1.0f*distance_factor*0.25f);
                curr=curr->next;
            }
            threatQueue.push({i,score});
        }
    }

    bool getmost_dangerouslane(threat &out){
        if(threatQueue.empty())return false;
        out=threatQueue.top();
        return true;
    }

    vector<threat> getRankedLanes() const {
        auto copy = threatQueue;
        vector<threat> ranked;
        while (!copy.empty()) {
            ranked.push_back(copy.top());
            copy.pop();
        }
        return ranked;
    }

    void scheduleRoom(uint32_t room_id, uint64_t due_ms) {
        dueQueue.push({ room_id, due_ms });
    }

    // Pop the next room whose scheduled time has arrived (now_ms >= due_ms)
    bool popDueRoom(uint64_t now_ms, Roomevent& out) {
        if (dueQueue.empty()) return false;
        if (dueQueue.top().due_ms > now_ms) return false;

        out = dueQueue.top();
        dueQueue.pop();
        return true;
    }

    void clearSchedule() {
        while (!dueQueue.empty()) {
            dueQueue.pop();
        }
    }
};
