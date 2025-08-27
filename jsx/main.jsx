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
  onDrop = (event) => {}
  onDragOver = (event) => {}
  
  render(properties) {
    return <td class={properties.class+" slot"} ondrop={this.onDrop} ondragover={this.onDragOver}>{properties.children}</td>
  }
}

class Board extends Component {
  state = {
    board:
      [ [0, 1, 2, 0, 0]
      , [0, 0, 5, 0, 0]
      , [0, 0, 3, 0, 0]
      , [0, 0, 0, 0, 0]
      , [0, 0, 0, 0, 0]
      ]
  };
  
  renderPawn(cell) {
    switch(cell & 3) {
      case 0: return;
      case 1: return <Pawn class="player0" />;
      case 2: return <Pawn class="player1" />;
      case 3: return <FlowPawn />
      default: return;
    }
  }

  render() {
    const renderRow = (row, row_i) => {
      const renderCell = (cell, col_i) => {
        const index = 5*row_i+col_i;
        const slotclass = (cell & 4) ? "previous-slot" : "";
        return(
          <Slot key={index} class={slotclass} id={"slot_"+index.toString()}>
            {this.renderPawn(cell)}
          </Slot>
          );
      }
      return <tr>{row.map(renderCell)}</tr>;
    }

    return <table>{ this.state.board.map(renderRow) }</table>;
  }
}

class App extends Component {
  render() {
    return <Board />;
  }
}

render(<App />, document.getElementById('app'));
