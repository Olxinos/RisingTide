#include <emscripten.h>
#include "game.hpp"

extern "C" {
    
void* make_game_state() {
    return new GameState();
}
void destroy_game_state(void* game_state) {
    delete(reinterpret_cast<GameState*>(game_state));
}
    
void* make_montecarlo_tree_search(void* game_state, int n_max_visits) {
    return new MonteCarloTreeSearch
        (*reinterpret_cast<GameState*>(game_state), n_max_visits);
}
void destroy_montecarlo_tree_search(void* mcts) {
    delete(reinterpret_cast<MonteCarloTreeSearch*>(mcts));
}
void* make_rng() {
    return new std::default_random_engine(std::random_device{}());
}
void destroy_rng(void* rng) {
    delete(reinterpret_cast<std::default_random_engine*>(rng));
}

void* get_board_description(void* game_state) {
    const GameState& game_instance = *reinterpret_cast<GameState*>(game_state);
    return new GameState::board_description_type
        (game_instance.get_board_description());
}
void destroy_board_description(void* board) {
    delete(reinterpret_cast<GameState::board_description_type*>(board));
}

void play(void* game_state, int row, int column, int move_disambiguator) {
    GameState& game_instance = *reinterpret_cast<GameState*>(game_state);
    game_instance.play
        (GameState::to_bitfield(row, column), move_disambiguator != 0);
}

void run_mcts(void* game_state, void* mcts, void* rng) {
    GameState& game_instance = *reinterpret_cast<GameState*>(game_state);
    MonteCarloTreeSearch& mcts_instance =
        *reinterpret_cast<MonteCarloTreeSearch*>(mcts);
    std::default_random_engine& rng_instance =
        *reinterpret_cast<std::default_random_engine*>(rng);
    mcts_instance.opponent_play(game_instance);
    game_instance = mcts_instance.next(rng_instance);
}

};
