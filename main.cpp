#include "game.hpp"
#include <array>
#include <cstdint>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <cstring>

std::ostream& operator<<(std::ostream& out, const GameState& state) {
    GameState::board_description_type board = state.get_board_description();
    const std::uint_fast8_t n = GameState::grid_size;
    out << " ABCDE";
    std::uint_fast8_t cell_i = 0;
    for(std::uint_fast8_t row = 0 ; row < n ; ++row) {
        out << '\n' << static_cast<int>(row+1);
        for(std::uint_fast8_t col = 0 ; col < n ; ++col, ++cell_i) {
            char c;
            switch(board[cell_i] & ~GameState::PreviousFlowPawn) {
                case GameState::Empty   : c = '.'; break;
                case GameState::P0Pawn  : c = 'X'; break;
                case GameState::P1Pawn  : c = 'O'; break;
                case GameState::FlowPawn: c = 'C'; break;
                default                 : c = '?'; break;
            }
            out << c;
        }
    }
    return out;
}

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
