import { render, Component } from 'preact';
import * as React from 'preact';

class Pawn extends Component {
  render(properties) {
    return <div class={properties.class+" pawn"}></div>;
  }
}

class FlowPawn extends Component {
  onDragStart = (event) => {
    event.dataTransfer.setData("text/plain", event.target.id);
    event.effectAllowed = "move";

    // highlight all possible target cells
  };

  onDragEnd = (event) => {
  };

  render() {
    return <div id="flow-pawn" class="pawn" draggable="true" ondragstart={this.onDragStart} ondragend={this.onDragEnd}></div>;
  }
}

class Slot extends Component {
  state = { highlight: false };

  onClick = (event) => {
    if(this.legal_pawn) {
      this.play_function(this.index, false);
    } else if(this.legal_flow) {
      this.play_function(this.index, true);
    }
  }
  onDrop = (event) => {
    if(this.legal_flow) {
       this.play_function(this.index, true);
    }
  }
  onDragOver = (event) => {
    if(this.legal_flow) {
      event.preventDefault();
      // ...
    }
  }
  onDragEnter = (event) => {
    if(this.legal_flow) {
      event.preventDefault();
      // ...
    }
  }
  
  render(properties) {
    this.legal_pawn = properties.legal_pawn;
    this.legal_flow = properties.legal_flow;
    this.previous_flow = properties.previous_flow;
    this.play_function = properties.play_function;
    this.index = properties.index;
    const cssclass =
          " slot"
        + ((this.legal_pawn || this.legal_flow) ? " legal":"");
    const csspawndecoratorclass =
          "slot-decorator "
        + ((this.legal_pawn) ? " legal" : "");
    const cssflowdecoratorclass =
          "slot-decorator "
        + ((this.legal_flow) ? " legal-flow" : "")
        + ((this.previous_flow) ? " previous-slot" : "");
    return(
      <td key={properties.index} class={cssclass} onclick={this.onClick} ondrop={this.onDrop} ondragover={this.onDragOver} ondragenter={this.onDragEnter} id={"slot"+this.index.toString()}>
        <div class={csspawndecoratorclass}></div>
        <div class={cssflowdecoratorclass}></div>
        {properties.children}
      </td>);
  }
}

class Board extends Component {
  state = {
    board: []
  , legal_flow_pawn_move: []
  , legal_pawn_placement: []
  };

  constructor() {
    super();
    this.game = cpp.make_game_state();
    this.mcts = cpp.make_montecarlo_tree_search(this.game, 10000);
    this.rng  = cpp.make_rng();
    this.game_ended = false;
    this.refreshBoard();
  }
  
  toIndex(row, column) {
    return (5 * row) + column;
  }

  refreshBoard() {
    if(this.game_ended) { return; }
    const rawboard = cpp.get_board_description(this.game);
    let new_state = {};
    new_state.board = [...Array(5).keys()].map
      ( i => [...Array(5).keys()].map( j => cpp.board_at(rawboard, this.toIndex(i, j)) ) );
    cpp.destroy_board_description(rawboard);
    const legal_moves = cpp.get_legal_move_list(this.game);
    new_state.legal_flow_pawn_move =
      [...Array(cpp.n_flow_pawn_moves(legal_moves)).keys()].map
        ( i => cpp.nth_flow_pawn_move(legal_moves, i) );
    new_state.legal_pawn_placement =
      [...Array(cpp.n_pawn_placements(legal_moves)).keys()].map
        ( i => cpp.nth_pawn_placement(legal_moves, i) );
    cpp.destroy_move_list(legal_moves);
    this.setState(new_state);
  }
  
  renderPawn(cell) {
    switch(cell & 3) {
      case 0: return;
      case 1: return <Pawn class="player0" />;
      case 2: return <Pawn class="player1" />;
      case 3: return <FlowPawn />
      default: return;
    }
  }

  check_for_wincon() {
    const end = cpp.is_loss(this.game);
    const active_player = cpp.active_player(this.game);
    this.refreshBoard();
    this.game_ended = end;
    if(this.game_ended) {
      cpp.destroy_montecarlo_tree_search(this.mcts);
      cpp.destroy_game_state(this.game);
      render(<span><Pawn class={"player"+(1-active_player)} /><div class="message-text"><p>wins!</p></div></span>, document.getElementById('message-area'));
    }
  }

  play = (index, move_disambiguator) => {
    const row    = Math.floor(index / 5);
    const column = index % 5;
    cpp.play(this.game, row, column, move_disambiguator);
    this.check_for_wincon();
    if(!this.game_ended) {
      cpp.run_mcts(this.game, this.mcts, this.rng);
      this.check_for_wincon();
    }
  }

  render() {
    const renderRow = (row, row_i) => {
      const renderCell   = (cell, col_i) => {
        const index      = this.toIndex(row_i, col_i);
        const legal_flow = this.state.legal_flow_pawn_move.includes(index) && !this.game_ended;
        const legal_pawn = this.state.legal_pawn_placement.includes(index) && !this.game_ended;
        return(
          <Slot index={index} legal_flow={legal_flow} legal_pawn={legal_pawn} play_function={this.play} previous_flow={(cell & 4) > 0}>
            {this.renderPawn(cell)}
          </Slot>
          );
      }
      return <tr>{row.map(renderCell)}</tr>;
    }

    return <table>{ this.state.board.map(renderRow) }</table>;
  }
}

class MessageArea extends Component {
  render() {
    return <div id="message-area"></div>;
  }
}

class App extends Component {
  render() {
    return <div><Board /><MessageArea /></div>;
  }
}

render(<App />, document.getElementById('app'));
