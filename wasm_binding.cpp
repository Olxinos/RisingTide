#include <emscripten.h>
#include "game.hpp"

extern "C" {
    
void* EMSCRIPTEN_KEEPALIVE make_game_state() {
    return new GameState();
}
void EMSCRIPTEN_KEEPALIVE destroy_game_state(void* game_state) {
    delete(reinterpret_cast<GameState*>(game_state));
}
    
void* EMSCRIPTEN_KEEPALIVE make_montecarlo_tree_search(void* game_state, int n_max_visits) {
    return new MonteCarloTreeSearch
        (*reinterpret_cast<GameState*>(game_state), n_max_visits);
}
void EMSCRIPTEN_KEEPALIVE destroy_montecarlo_tree_search(void* mcts) {
    delete(reinterpret_cast<MonteCarloTreeSearch*>(mcts));
}
void* EMSCRIPTEN_KEEPALIVE make_rng() {
    // FIXME: random_device doesn't seem to play well with emscripten
    return new std::default_random_engine(/*std::random_device{}()*/0);
}
void EMSCRIPTEN_KEEPALIVE destroy_rng(void* rng) {
    delete(reinterpret_cast<std::default_random_engine*>(rng));
}

void* EMSCRIPTEN_KEEPALIVE get_board_description(void* game_state) {
    const GameState& game_instance = *reinterpret_cast<GameState*>(game_state);
    return new GameState::board_description_type
        (game_instance.get_board_description());
}

int EMSCRIPTEN_KEEPALIVE active_player(void* game_state) {
    return reinterpret_cast<GameState*>(game_state)->active_player() > 0;
}

int EMSCRIPTEN_KEEPALIVE board_at(void* board, int cell) {
    return (*reinterpret_cast<GameState::board_description_type*>(board))[cell];
}

void EMSCRIPTEN_KEEPALIVE destroy_board_description(void* board) {
    delete(reinterpret_cast<GameState::board_description_type*>(board));
}

void* EMSCRIPTEN_KEEPALIVE get_legal_move_list(void* game_state) {
    const GameState& game_instance = *reinterpret_cast<GameState*>(game_state);
    return new GameState::move_list_type(game_instance.list_legal_moves());
}

int EMSCRIPTEN_KEEPALIVE n_flow_pawn_moves(void* move_list) {
    return popcount(reinterpret_cast<GameState::move_list_type*>(move_list)->flow_pawn_movement);
}

int EMSCRIPTEN_KEEPALIVE n_pawn_placements(void* move_list) {
    return popcount(reinterpret_cast<GameState::move_list_type*>(move_list)->pawn_placement);
}

int EMSCRIPTEN_KEEPALIVE nth_flow_pawn_move(void* move_list, int n) {
    GameState::bitfield_type move =
        reinterpret_cast<GameState::move_list_type*>
            (move_list)->flow_pawn_movement;
    for(int i = 0 ; i < n ; ++i, move &= move -1);
    move ^= move & (move - 1);
    return GameState::to_index(move);
}

int EMSCRIPTEN_KEEPALIVE nth_pawn_placement(void* move_list, int n) {
    GameState::bitfield_type move =
        reinterpret_cast<GameState::move_list_type*>
            (move_list)->pawn_placement;
    for(int i = 0 ; i < n ; ++i, move &= (move - 1));
    move ^= move & (move - 1);
    return GameState::to_index(move);
}

void EMSCRIPTEN_KEEPALIVE destroy_move_list(void* move_list) {
    delete(reinterpret_cast<GameState::move_list_type*>(move_list));
}

void EMSCRIPTEN_KEEPALIVE play(void* game_state, int row, int column, int move_disambiguator) {
    GameState& game_instance = *reinterpret_cast<GameState*>(game_state);
    game_instance.play
        (GameState::to_bitfield(4-row, 4-column), move_disambiguator != 0);
}

int EMSCRIPTEN_KEEPALIVE is_loss(void* game_state) {
    const GameState& game_instance = *reinterpret_cast<GameState*>(game_state);
    return game_instance.is_loss();
}

void EMSCRIPTEN_KEEPALIVE run_mcts(void* game_state, void* mcts, void* rng) {
    GameState& game_instance = *reinterpret_cast<GameState*>(game_state);
    MonteCarloTreeSearch& mcts_instance =
        *reinterpret_cast<MonteCarloTreeSearch*>(mcts);
    std::default_random_engine& rng_instance =
        *reinterpret_cast<std::default_random_engine*>(rng);
    mcts_instance.opponent_play(game_instance);
    game_instance = mcts_instance.next(rng_instance);
}

};
