import element from "./utils.js";
import { pieceToImageName } from "./notation.js";

class BoardUI {
    constructor(board_elementId, server_url) {

        this.board_element = document.getElementById(board_elementId);
        this.server_url = server_url;
        this.squares = [];

        for (let j = 0; j < 8; j++) {
            for (let i = 0; i < 8; i++) {
                const square = this.makeSquareDOM(i, j)
                this.squares.push(square);
                this.board_element.append(square.square_dom);
            }
        }

        this.selected_square = -1;
        this.previous_from_square = -1;
        this.previous_to_square = -1;
    }

    makeSquareDOM(i, j) {
        const square = {    
            square_dom: element("div", "board__square"),
            piece: "-",
            piece_img: element("img", "piece"),
            img_update_needed: true,
            i: i,
            j: j
        }

        if ((i + j) % 2 == 1) {
            square.square_dom.classList.add("white");
        }
        else {
            square.square_dom.classList.add("black");
        }

        square.square_dom.addEventListener("click", async () => {
            let square_index = 8 * j + i;
            await this.selectSquare(square_index);
        });

        square.square_dom.append(square.piece_img);
        return square;  
    }

    // check if a character is a valid piece character
    isPieceChar(char) {
        let is_piece =  
            char == "R" || char == "N" || char == "B" || char == "Q" || char == "K" || char == "P" ||
            char == "r" || char == "n" || char == "b" || char == "q" || char == "k" || char == "p" ||
            char == "-";
        return is_piece;

    }

    // fetch the full board from the C++ server
    async getBoard() {
        try {
            const res = await fetch(`${this.server_url}/board`);
            const text = await res.text();
            let successful_update = this.updateState(text);

            if (!successful_update) {
                console.error("Failed to update board, message from server unclear.");
            }
        } catch (err) {
            console.error("Failed to fetch board:", err);
        }
    }

    // update internal board state and render
    updateState(boardStr) {
        // string format: each square is represented by a character, all separated by ,
        let board_chars = boardStr.split(',');
        if (board_chars.length != 64) return false;

        for (let i = 0; i < 64; i++) {
            if (!this.isPieceChar(board_chars[i])) return false;
        }

        for (let i = 0; i < 64; i++) {
            let square = this.squares[i];
            if (square.piece !== board_chars[i]) {
                square.piece = board_chars[i];
                square.img_update_needed = true;
            }
        }

        this.renderPieces();
        return true;
    }

    // re-render entire board with new pieces
    renderPieces() {
        for (let i = 0; i < this.squares.length; i++) {
            let square = this.squares[i];

            if (square.img_update_needed) {
                if (square.piece == "-") {
                    square.piece_img.style.display = "none";
                    square.piece_img.src = "";
                }
                else {
                    square.piece_img.style.display = "block";
                    square.piece_img.src = "./frontend/images/pieces/" + pieceToImageName(square.piece);
                }
                square.img_update_needed = false;
            }
        }
    }

    // respond to user clicking on board
    async selectSquare(square_index) {
        // if no square is currently selected, select this one
        if (this.selected_square === -1) {
            this.selected_square = square_index;
        }

        // otherwise, 2 squares have now been selected, we can make a move
        else {
            let made_move = await this.sendMove(this.selected_square, square_index);
            if (made_move) {
                this.previous_from_square = this.selected_square;
                this.previous_to_square = square_index;
            }
            this.selected_square = -1;
        }
    }

    // send move to server and verify that the move was executed. if yes, update the board
    async sendMove(from_square, to_square) {
        let from_string = from_square.toString();
        let to_string = to_square.toString();

        if (from_string.length === 1) from_string = "0" + from_string;
        if (to_string.length === 1) to_string = "0" + to_string;

        let message = from_string + ',' + to_string;

        const response = await fetch(`${this.server_url}/move`, {
            method: 'POST',
            headers: { 'Content-Type': 'text/plain' },  // Simple content type
            body: message
        });
        const text = await response.text();

        if (text === "ERROR") {
            console.error("Failed to send move, message from server unclear.");
            return false;
        }
        else if (text === "FAIL") {
            console.log("Invalid move!"); // replace this with some form of audio or visual response (to be added)
            return false;
        }
        else if (text === "OK") {
            await this.getBoard();
            return true;
        }
        else {
            console.error("Unknown response message: " + text);
            return false;
        }
    }
}

// create one instance of the board
const boardUI = new BoardUI("board", "http://localhost:8080");
boardUI.getBoard();