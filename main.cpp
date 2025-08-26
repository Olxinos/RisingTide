#include <array>
#include <cstdint>
#include <cassert>
#include <iostream>
#include <vector>
#include <memory>
#include <cmath>
#include <random>
#include <string>
#include <cstring>

std::uint_fast64_t erase_least_significant_bit(std::uint_fast64_t x) noexcept {
    return x & (x-1);
}

std::uint_fast8_t popcount(std::uint_fast64_t x) noexcept {
    std::uint_fast8_t n = 0;
    for( ; x > 0 ; ++n, x = erase_least_significant_bit(x) );
    return n;
}

class GameState {
public:
    using bitfield_type = std::uint_fast64_t;
    static constexpr std::uint_fast8_t grid_size = 5;
    static constexpr std::uint_fast8_t padding_length = 3;
    static constexpr bitfield_type mask = 0x1F1F1F1F1Ful;
    static constexpr bitfield_type player_mask = 0x8000000000000000ul;
   
    constexpr GameState() noexcept
    : occupied(0x00000000ul)
    , team(0x00000000ul)
    , special(0x0000040000ul)
    , previous_flow_position(0x0000000000ul) {}
    
    static constexpr bitfield_type to_bitfield
        (std::uint_fast8_t row, std::uint_fast8_t col)
    noexcept {
        return 0x1ul << (row * (grid_size + padding_length) + col);
    }
    
    static constexpr bitfield_type orthogonal_mask
        (bitfield_type x, std::uint_fast8_t count)
    noexcept {
        assert(count <= padding_length+1);
        return
              (x << count)
            | (x >> count)
            | (x << count * (grid_size + padding_length))
            | (x >> count * (grid_size + padding_length));
    }
    
    struct move_list_type {
        bitfield_type flow_pawn_movement;
        bitfield_type pawn_placement;
    };
    
    constexpr move_list_type list_legal_moves() const noexcept {
        const bitfield_type player         = active_player();
        const bitfield_type flow_pawn      = special & mask;
        const bitfield_type adjacency_mask = orthogonal_mask(flow_pawn, 1);
        const bitfield_type same_team      = (player ? team : ~team) & occupied;
        const std::int_fast8_t n_same_team_adjacent =
            static_cast<std::int_fast8_t>(popcount(same_team & adjacency_mask));
        const bitfield_type all_jump_candidates =
              orthogonal_mask(flow_pawn, n_same_team_adjacent)
            & ~flow_pawn
            & ~same_team
            & ~previous_flow_position
            & mask;
        const bitfield_type all_pawn_candidates =
            adjacency_mask & ~occupied & mask;
        return{all_jump_candidates, all_pawn_candidates};
    }
    
private:
    constexpr GameState& move_flow_pawn(bitfield_type position) noexcept {
        assert(erase_least_significant_bit(position) == 0);
        assert(position > 0);
        const bitfield_type player = active_player();
        previous_flow_position = special & mask;
        special   = position | (player ^ player_mask);
        occupied &= ~position;
        team     &= ~position;
        return *this;
    }
    
    constexpr GameState& place_pawn(bitfield_type position) noexcept {
        assert(erase_least_significant_bit(position) == 0);
        assert(position > 0);
        const bitfield_type player = active_player();
        if(previous_flow_position != position) {
            previous_flow_position = special & mask;
        }
        special  ^= player_mask;
        occupied |= position;
        team     |= (player ? position : 0x0000000000000000u);
        return *this;
    }
public:
    // the boolean flag can be set to any value when there's no ambiguity
    constexpr bool play(bitfield_type position, bool move) noexcept {
        assert(erase_least_significant_bit(position) == 0);
        const move_list_type legal_moves = list_legal_moves();
        if((position & legal_moves.pawn_placement) > 0 && !move) {
            place_pawn(position);
            return true;
        }
        if(position & legal_moves.flow_pawn_movement) {
            move_flow_pawn(position);
            return true;
        }
        return false;
    }
    
    constexpr std::pair<std::array<GameState, 8>, std::uint_fast8_t>
    next_state() const noexcept {
        std::array<GameState, 8> candidate;
        auto [all_jump_candidates, all_pawn_candidates] = list_legal_moves();
        auto it = candidate.begin();
        while(all_jump_candidates > 0) {
            bitfield_type jump_candidate = all_jump_candidates;
            all_jump_candidates =
                erase_least_significant_bit(all_jump_candidates);
            jump_candidate ^= all_jump_candidates;
            *it = GameState(*this).move_flow_pawn(jump_candidate);
            ++it;
        }
        while(all_pawn_candidates > 0) {
            bitfield_type pawn_candidate = all_pawn_candidates;
            all_pawn_candidates =
                erase_least_significant_bit(all_pawn_candidates);
            pawn_candidate ^= all_pawn_candidates;
            *it = GameState(*this).place_pawn(pawn_candidate);
            ++it;
        }
        const std::uint_fast8_t n_legal = std::distance(candidate.begin(), it);
        for( ; it != candidate.end() ; ++it) { it->special = 0x0u; }
        return{candidate, n_legal};
    }
    
    constexpr bitfield_type active_player() const noexcept {
        return special & player_mask;
    }
    
    constexpr bool can_move() const noexcept {
        const auto [flow_pawn_movement, pawn_placement] = list_legal_moves();
        return flow_pawn_movement > 0 || pawn_placement > 0;
    }
    
    constexpr bool last_active_player_has_linking_path() const noexcept {
        constexpr bitfield_type west_mask  = 0x0000001010101010u;
        constexpr bitfield_type east_mask  = 0x0000000101010101u;
        constexpr bitfield_type north_mask = 0x0000001F00000000u;
        constexpr bitfield_type south_mask = 0x000000000000001Fu;
        constexpr std::uint_fast8_t max_link_length = grid_size * grid_size;
        // FIXME: better bound for max_link_length? what's the maximum length among all winning boards minimum linking path lengths?
        /* best I have is 11:
         * X....
         * XXXX.
         * ...X.
         * XXXX.
         * X....
         * but longer paths might be possible
         */
        const bitfield_type last_team  =
            (active_player() ? ~team : team) & occupied;
        bitfield_type east_west_link   = last_team & east_mask;
        bitfield_type north_south_link = last_team & north_mask;
        for(int i = 0 ; i < max_link_length ; ++i) {
            east_west_link   |= orthogonal_mask(east_west_link  , 1) & last_team;
            north_south_link |= orthogonal_mask(north_south_link, 1) & last_team;
        }
        return
              (east_west_link   & west_mask )
            | (north_south_link & south_mask);
    }
    
    constexpr bool is_loss() const noexcept {
        return !can_move() || last_active_player_has_linking_path();
    }
    
    constexpr bool is_legal() const noexcept { return special > 0; }
    
private:
    friend bool operator==(const GameState& lhs, const GameState& rhs) {
        return
               lhs.occupied == rhs.occupied
            && lhs.team == rhs.team
            && lhs.special == rhs.special;
    }
    
    friend std::ostream& operator<<(std::ostream& out, const GameState& state) {
        bitfield_type mask = 0x1ul << ((grid_size+padding_length) * grid_size);
        out << " ABCDE";
        for(std::uint_fast8_t row = 0 ; row < grid_size ; ++row) {
            mask >>= padding_length;
            out << '\n' << (row+1) ;
            for(std::uint_fast8_t col = 0 ; col < grid_size ; ++col) {
                mask >>= 1;
                if(state.special & mask) {
                    out << 'C';
                } else if(state.occupied & mask) {
                    out << (state.team & mask ? 'O':'X');
                } else {
                    out << '.';
                }
            }
        }
        return out;
    }
    bitfield_type occupied;
    bitfield_type team;
    bitfield_type special;
    bitfield_type previous_flow_position;
};

enum Outcome : std::uint_fast8_t {
    Win          = 3
,   Loss         = 0
,   Inconclusive = 1
};

constexpr std::size_t score(Outcome o) noexcept { return o; }

template<class Rng>
Outcome simulate_random_game
    (GameState state, bool opponent_play, std::size_t n_max_steps, Rng&& rng)
{   bool win = opponent_play;
    if(state.is_loss()) { return win ? Win : Loss; }
    for(std::size_t i = 0 ; i < n_max_steps ; ++i) {
        win = !win;
        const auto [flow_pawn_movement, pawn_placement] =
            state.list_legal_moves();
        const std::uint_fast8_t n_legal_flow_pawn_moves =
            popcount(flow_pawn_movement);
        const std::uint_fast8_t n_legal_moves =
            n_legal_flow_pawn_moves + popcount(pawn_placement);
        std::uniform_int_distribution<> dist(0, n_legal_moves-1);
        std::uint_fast8_t roll = dist(std::forward<Rng>(rng));
        GameState::bitfield_type legal_moves;
        bool flow_pawn_movement_flag;
        if(roll < n_legal_flow_pawn_moves) {
            legal_moves = flow_pawn_movement;
            flow_pawn_movement_flag = true;
        } else {
            legal_moves = pawn_placement;
            flow_pawn_movement_flag = false;
            roll -= n_legal_flow_pawn_moves;
        }
        for(std::uint_fast8_t j = 0 ; j < roll ; ++j) {
            legal_moves = erase_least_significant_bit(legal_moves);
        }
        legal_moves ^= erase_least_significant_bit(legal_moves);
        state.play(legal_moves, flow_pawn_movement_flag);
        if(state.is_loss()) { return win ? Win : Loss; }
    }
    return Inconclusive;
}

class MonteCarloTreeNode {
public:
    static constexpr std::size_t n_max_steps = 512;
    static constexpr float exploration_constant = 1.414f;
    
    MonteCarloTreeNode(const GameState& state)
    : state(state)
    , child()
    , n_children(0)
    , n_scored_points(0)
    , n_visits(0) {}
    
    constexpr float avg_score() const noexcept {
        return
              static_cast<float>(n_scored_points + 1)
            / static_cast<float>(n_visits * score(Win) + 1);
    }
    
    // UCT stands for Upper Confidence Tree and is the default scoring formula for MCTS
    constexpr float uct_score
        (bool opponent_play, std::size_t n_parent_visits)
    const noexcept {
        const float exploration_score =
              std::sqrt(std::logf(n_parent_visits)/static_cast<float>(n_visits))
            * exploration_constant;
        return
              (opponent_play ? 1.f - avg_score(): avg_score())
            + exploration_score;
    }
    
    template<class Rng>
    Outcome visit(bool opponent_play, Rng&& rng) {
        Outcome o;
        if(n_visits == 0) {
            const auto [next_state_list, n_states] = state.next_state();
            for(std::uint_fast8_t i = 0 ; i < n_states ; ++i) {
                child[i] = std::make_unique<MonteCarloTreeNode>
                    (next_state_list[i]);
            }
            n_children = n_states;
            o = simulate_random_game
                (state, opponent_play, n_max_steps, std::forward<Rng>(rng));
        } else {
            if(n_children == 0) { return opponent_play ? Win : Loss; }
            float best_score = 0.f;
            std::uint_fast8_t best_child_index = 0;
            for(std::uint_fast8_t i = 0 ; i < n_children ; ++i) {
                const float score = child[i]->uct_score
                    (opponent_play, n_visits);
                if(score > best_score) {
                    best_score = score;
                    best_child_index = i;
                }
            }
            o = child[best_child_index]->visit
                (!opponent_play, std::forward<Rng>(rng));
        }
        ++n_visits;
        n_scored_points += score(o);
        return o;
    }
    
    const GameState& get_state() const noexcept { return state; }
    
    std::unique_ptr<MonteCarloTreeNode> extract_best_child() noexcept {
        assert(n_children > 0);
        float best_score = 0.f;
        std::uint_fast8_t best_child_index = 0;
        for(std::uint_fast8_t i = 0 ; i < n_children ; ++i) {
            const float score = child[i]->avg_score();
            if(score > best_score) {
                best_score = score;
                best_child_index = i;
            }
        }
        return std::move(child[best_child_index]);
    }
    
    std::unique_ptr<MonteCarloTreeNode> extract_child
        (const GameState& state)
    noexcept {
        for(std::uint_fast8_t i = 0 ; i < n_children ; ++i) {
            if(child[i]->get_state() == state) { return std::move(child[i]); }
        }
        return std::make_unique<MonteCarloTreeNode>(state);
    }
    
private:
    GameState state;
    std::array<std::unique_ptr<MonteCarloTreeNode>, 8> child;
    std::uint_fast8_t n_children;
    std::size_t n_scored_points;
    std::size_t n_visits;
};

class MonteCarloTreeSearch {
public:
    MonteCarloTreeSearch(const GameState& state, std::size_t n_max_visits)
    : root(std::make_unique<MonteCarloTreeNode>(state))
    , n_max_visits(n_max_visits) {}
    
    template<class Rng>
    const GameState& next(Rng&& rng) {
        for(std::size_t i = 0 ; i < n_max_visits ; ++i) {
            root->visit(false, std::forward<Rng>(rng));
        }
        root = root->extract_best_child();
        return root->get_state();
    }
    
    void opponent_play(const GameState& state) {
        root = root->extract_child(state);
    }
    
private:
    std::unique_ptr<MonteCarloTreeNode> root;
    std::size_t n_max_visits;
};

enum player_type : std::uint_fast8_t {
    Player0 = 0
,   Player1 = 1
};

constexpr player_type other(player_type p) noexcept {
    return static_cast<player_type>(1 - p);
}

class Controller {
public:
    virtual void play(GameState&) = 0;
    virtual ~Controller() = default;
};

class MctsController : public Controller {
public:
    MctsController(const GameState& state, std::size_t n_max_visits)
    : rng(std::random_device{}())
    , search(state, n_max_visits) {}
    
    virtual void play(GameState& state) {
        search.opponent_play(state);
        state = search.next(rng);
    }
    
    virtual ~MctsController() = default;
    
private:
    std::default_random_engine rng;
    MonteCarloTreeSearch search;
};

class PlayerController : public Controller {
public:
    PlayerController() {}
    
    static bool legal_position_string(const std::string& position) noexcept {
        if(position.size() < 2 || position.size() > 3) { return false; }
        return
               '1' <= position[0] && position[0] <= '5'
            && 'A' <= position[1] && position[1] <= 'E'
            && (position.size() == 2 || position[2] == 'm');
    }
    
    virtual void play(GameState& state) {
        std::string position_str;
        GameState::bitfield_type play;
        bool move_flag;
        bool legal_move = true;
        do {
            if(!legal_move) { std::cerr << "illegal move\n"; }
            std::cin >> position_str;
            while(!legal_position_string(position_str)) {
                std::cerr << "ill-formed position string\n";
                std::cin >> position_str;
            }
            play = GameState::to_bitfield
                ('5' - position_str[0], 'E' - position_str[1]);
            move_flag = position_str.size() > 2;
        } while(!(legal_move = state.play(play, move_flag)));
    }
};

void print_help(std::ostream& out) {
    out <<
        "usage: ./a.out [options]\n"
        "\n"
        "--player0 n\n"
        "--player1 n\n"
          "\tSets the number of MCTS iterations done by the first and second\n"
          "\tplayer respectively. If n is 0, that player is controlled from\n"
          "\tstdin instead (defaults are 0 for player0 and 1000000 for\n"
          "\tplayer1).\n"
        "--help\n"
          "\tprint this message\n";
}

int main(int argc, char* argv[]) {
    bool play       = true;
    bool ill_formed = false;
    std::array<std::size_t, 2> n_max_visits_per_player{0, 1000000};
    
    for(int i = 1 ; i < argc ; ++i) {
        if(std::strcmp(argv[i], "--help") == 0) {
            play = false;
        } else if(std::strcmp(argv[i], "--player0") == 0) {
            if(++i >= argc) { ill_formed = true; break; }
            n_max_visits_per_player[0] = std::atol(argv[i]);
        } else if(std::strcmp(argv[i], "--player1") == 0) {
            if(++i >= argc) { ill_formed = true; break; }
            n_max_visits_per_player[1] = std::atol(argv[i]);
        } else { ill_formed = true; break; }
    }
    play = play && !ill_formed;
    if(play) {
        GameState game;
        player_type p = Player0;
        std::array<std::unique_ptr<Controller>, 2> controller;
        for(std::uint_fast8_t i = 0 ; i < controller.size() ; ++i) {
            if(n_max_visits_per_player[i] > 0) {
                controller[i] = std::make_unique<MctsController>
                    (game, n_max_visits_per_player[i] );
            } else {
                controller[i] = std::make_unique<PlayerController>();
            }
        }
        while(!game.is_loss()) {
            std::cout << game << std::endl;
            controller[p]->play(game);
            p = other(p);
        }
        std::cout << game << std::endl;
        std::cout << "player " << static_cast<int>(other(p)) << " wins!\n";
    } else {
        print_help(std::cout);
        if(ill_formed) { return 1; }
    }
}
