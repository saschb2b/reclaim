// A land as the engine shows it: pieces of 64 x 64 cells, each with its ground, what grows and stands on it, and the shape of its water.
//
// All of it is there twice, dry and awake. What the water changes knows when that comes to its place (Land::when), so one number says how far it is.
#pragma once

#include <memory>
#include <vector>

#include "draw/graphics.h"
#include "game/look/cover.h"
#include "game/look/pools.h"
#include "game/look/things.h"
#include "game/rules/coming.h"
#include "game/rules/rules.h"
#include "view/ground.h"
#include "view/rooms.h"
#include "view/scene.h"

namespace reclaim {

class LandModel {
public:
    LandModel(beyond::Graphics& graphics, beyond::RoomModels& rooms) : graphics_(graphics), rooms_(rooms) {}
    ~LandModel() { clear(); }
    LandModel(const LandModel&) = delete;
    LandModel& operator=(const LandModel&) = delete;

    void begin(const Rules& state);  // what was there before goes
    bool step();                     // builds a portion. False if all is there
    double done() const { return pieces_.empty() ? 0 : static_cast<double>(built_) / static_cast<double>(pieces_.size()); }
    void clear();

    // Before every picture: what has changed since the last one, for the part of the land that somebody sees
    void follow(const Rules& state, const beyond::Rectangle& seen);
    // For the map: each tree here as one sees it from straight above. They stay like that until all of them are as before.
    void lay_trees(const beyond::Rectangle& seen);
    void raise_trees();
    // The floor on the flat picture of the scene, and the shape of the water
    void lay(beyond::Scene& scene, const Rules& state);

private:
    static constexpr int kSide = 64;  // cells
    static constexpr int kFine = 4;
    static constexpr int kMostStraw = 8;
    struct Stalks {               // a card of loose straw, and the cell of its piece in which it lies
        uint32_t cell = 0, card = 0;
        uint32_t ends[2] = {}, halves[2] = {};  // the cells of the land where its stalks end, and half the way there
    };
    struct Piece {
        double left = 0, top = 0;
        int columns = 0, rows = 0;
        beyond::RoomModel* model = nullptr;
        int dry = 0, awake = 0, ash = 0;          // textures
        std::vector<beyond::Corner> grass;        // a copy of its meadow,
        std::vector<uint32_t> starts, cards;      // the cards of each cell in it, those that can burn
        std::vector<uint32_t> places;             // where each card lies in the mesh of what stands there, if it is in that one (the lighter qualities)
        std::vector<uint8_t> singed;              // in which step of burning each of those is (land_burnt.cpp),
        std::vector<Stalks> stalks;               // the loose straw, one cell after the other (land_straw.cpp),
        std::vector<uint8_t> strewn;              // and how much of its cell each of those has been told, with 1 more
        bool is_strewn = false;                   // All of them know it.
        std::vector<uint8_t> burnt;               // and what is shown of every cell and of those just outside
        std::vector<uint32_t> soot;               // the picture of its ash, with kFine places for a cell across and down,
        std::vector<uint8_t> grain;               // and the grain of the ground there
        std::vector<float> bed;  // how far inside the water when the lake is full. `inside` is how it stands now
        std::vector<float> inside, when, green, low, shade;  // of the water, of what grows, of what stays wet for long and below the trees, at the corners of the cells,
        std::vector<Span> greens;                 // from when until when each of those corners gets green,
        std::vector<float> edge;                  // how close below an edge that is (edge_at),
        std::vector<float> raised;                // how much the ground is raised there by what covers it (cover.h),
        std::vector<float> litter;                // and how many leaves will lie there in the autumn. Only at her home
        std::unique_ptr<Pool> pool;
        std::vector<std::pair<float, uint32_t>> floods;  // its cells that will lie in the water, in the order in which that comes,
        size_t flooded = 0;                              // and how many of them do by now
        uint32_t renews = 0;                      // the picture in which its shadows are made again, 0 for none
    };
    // When something begins to get green, and whether it is a tree that only sleeps. That never changes, and it takes long to find out.
    struct Growth {
        double when = 0;
        bool sleeps = false;
    };
    // Something that looks different from time to time, with its places in the mesh of its piece
    struct Slot {
        Thing thing;
        size_t piece = 0;
        uint32_t body = 0, bodies = 0, plant = 0, plants = 0;  // quads
        Growth growth;
        Look shown;
        int state = -1;  // in which of its states it is there, if it gets green slowly
        double turned = 0;
        bool has_shade = false;  // of its leaves
        bool is_laid = false;    // It is as the map shows it.
    };
    // What fire has of a cell, from 0 to 1
    struct Burnt {
        double soot = 0, grass = 0;
        bool is_fresh = false, has_grass = false;
    };
    Burnt burnt_at(const Rules& state, int column, int row) const;
    int burnt_step(const Rules& state, const beyond::Corner& root) const;
    void prepare_burnt(Piece& piece);
    void blacken(const Rules& state, Piece& piece, int column, int row);  // the ground of a cell of a piece,
    void singe(const Rules& state, Piece& piece, int column, int row);    // and what grows there
    void follow_fire(const Rules& state, const beyond::Rectangle& seen);
    void find_ends(Stalks& stalks, const beyond::Corner& corner) const;
    static bool is_straw(const Rules& state, uint32_t cell) { return state.land.ground[cell] == Ground::kStraw; }
    bool tread(const Rules& state);                                        // who walks over the straw, and whether nobody has been there before,
    int straw_at(const Rules& state, uint32_t middle, const Stalks& stalks) const;  // how much is left where a card lies, from 0 to kMostStraw,
    void follow_straw(const Rules& state, const beyond::Rectangle& seen);  // and the same in the picture

    void read(Piece& piece) const;
    static LandCorner corner_of(const Piece& piece, size_t at);
    // A piece knows how high everything is that stands in it, and so where shadows fall. What reaches over its border counts in the next one, too, and a tree
    // that gets its leaves throws another shadow than before.
    void join();
    static double come(const Rules& state);
    void spread(const std::vector<beyond::Corner>& corners, bool are_plants, const Piece* except);
    void grow_shade(Slot& slot);
    // How much of each kind of ground is around a place. Together they begin where that and `rag` make about one half: that border is ragged.
    struct Share {
        double path, bare, rock, sand, bed, rag;
        double open() const { return path + bare + rock + sand + bed; }
    };
    Share share_at(double x, double y, double inside) const;
    double edge_at(double x, double y) const;
    double shore_at(const Piece& piece, double x, double y) const;  // how far inside the water it will be, likewise
    void paint(Piece& piece, const beyond::Pixels& base, const beyond::GroundPlan& plan);
    void plant(Piece& piece, beyond::RoomModel& model);
    void build(size_t number);
    void let_light_in(beyond::HeightMap& heights, const beyond::RoomModel& model) const;
    void put(Slot& slot, const Look& look);
    void fill(const Slot& slot, Built built);
    static Growth growth_of(const Thing& thing, const Land& land);
    static Look look_of(const Thing& thing, const Growth& growth, const Rules& state);
    double at_corner(const std::vector<float>& of, const Piece& piece, double x, double y) const;

    beyond::Graphics& graphics_;
    beyond::RoomModels& rooms_;
    Land land_;
    std::unique_ptr<OldWorks> works_;             // what stands in it from before,
    std::unique_ptr<Cover> cover_;                // and what the wind has made of the ground
    std::vector<Piece> pieces_;
    std::vector<Slot> slots_;
    Rules first_;                                 // how it is when it is built
    size_t built_ = 0;
    bool is_joined_ = false;
    double wake_ = -1;                            // up to here the picture knows
    uint32_t pictures_ = 0;
    std::vector<uint8_t> trodden_;                // the cells of the land whose straw feet have parted,
    std::vector<Ground> swept_;                   // and the ground as it was when somebody last looked what the broom has left
    std::vector<uint8_t> much_;                   // how much is covered at the corners that somebody sees of a piece
    std::vector<uint8_t> changed_;                // the cells of a piece that fire has changed in this picture
};

}  // namespace reclaim
