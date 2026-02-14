import element from "./utils.js";
import { pieceToImageName } from "./notation.js";

const sounds = {
    move: new Audio("./frontend/sounds/move.mp3"),
    capture: new Audio("./frontend/sounds/capture.mp3"),
    castling: new Audio("./frontend/sounds/castling.mp3"),

    playSound(sound) {
        sound.currentTime = 0; // restart from beginning
        sound.play();
    }
};

for (let sound in sounds) {
    sounds[sound].volume = 0.5;
    sounds[sound].preload = "auto";
    sounds[sound].load();
}

class BoardUI {
    constructor(board_elementId, server_url) {

        this.selected_square = -1;
        this.previous_squares = [-1, -1];
        this.freemove_squares = [];
        this.capture_squares = [];

        this.board_element = document.getElementById(board_elementId);
        this.server_url = server_url;
        this.board_json = "";

        this.squares = [];

        for (let j = 0; j < 8; j++) {
            for (let i = 0; i < 8; i++) {
                const square = this.makeSquareDOM(i, j)
                this.squares.push(square);
                this.board_element.append(square.square_dom);
            }
        }
    }

    highlightSquare(square_index, highlight, remove = false) {
        if (square_index < 0 || square_index >= 64) return;
        if (remove) {
            this.squares[square_index].highlight_overlay.classList.remove(highlight);
        }
        else {
            this.squares[square_index].highlight_overlay.classList.add(highlight);
        }
    }

    makeSquareDOM(i, j) {
        const square = {    
            square_dom: element("div", "board__square"),
            highlight_overlay: element("div", "board__square__highlight"),
            piece: "-",
            piece_img: element("img", "piece"),
            i: i,
            j: j
        }

        square.piece_img.src = pieceToImageName("-");
        square.piece_img.style.display = "none";

        if ((i + j) % 2 == 1) {
            square.square_dom.classList.add("white");
        }
        else {
            square.square_dom.classList.add("black");
        }

        square.square_dom.addEventListener("click", async () => {
            let square_index = 8 * j + i;
            await this.clickSquare(square_index);
        });

        square.square_dom.append(square.piece_img);
        square.square_dom.append(square.highlight_overlay);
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

    // fetch the board json from server
    async getBoardJSON() {
        try {
            const res = await fetch(`${this.server_url}/board`);
            const data = await res.json();
            this.board_json = data;
        } 
        catch (err) {
            console.error("Failed to fetch board json:", err);
        }
    }

    // update internal board state and render
    async updateState() {
        await this.getBoardJSON();

        for (let i = 0; i < 64; i++) {
            let square = this.squares[i];

            if (square.piece !== this.board_json["board"][i]) {
                square.piece = this.board_json["board"][i];

                if (square.piece == "-") {
                    square.piece_img.style.display = "none";
                    square.piece_img.src = "";
                }

                else {
                    square.piece_img.style.display = "block";
                    square.piece_img.src = "./frontend/images/pieces/" + pieceToImageName(square.piece);
                }
            }
        }
        
        return true;
    }

    // respond to user clicking on board
    async clickSquare(square_index) {
        // if no square is currently selected, select this one
        if (this.selected_square === -1) {
            this.selected_square = square_index;
            this.squares[square_index].highlight_overlay.classList.add("selected");
            
            this.freemove_squares = [];
            this.capture_squares = [];

            this.board_json["moves"][this.selected_square].forEach((move_info) => {
                if (move_info["is_capture"]) this.capture_squares.push(move_info["to"]);
                else this.freemove_squares.push(move_info["to"]);
            })

            this.freemove_squares.forEach((square) => {
                this.highlightSquare(square, "freemove");
            });
            this.capture_squares.forEach((square) => {
                this.highlightSquare(square, "capture");
            });
        }

        // otherwise, 2 squares have now been selected, we can make a move
        else {
            this.freemove_squares.forEach((square) => {
                this.highlightSquare(square, "freemove", true);
            });
            this.capture_squares.forEach((square) => {
                this.highlightSquare(square, "capture", true);
            });
            
            let made_move = await this.sendMove(this.selected_square, square_index);

            if (made_move) {
                this.highlightSquare(this.previous_squares[0], "previous", true);
                this.highlightSquare(this.previous_squares[1], "previous", true);

                this.previous_squares[0] = this.selected_square;
                this.previous_squares[1] = square_index;

                this.highlightSquare(this.previous_squares[0], "previous");
                this.highlightSquare(this.previous_squares[1], "previous");
            }

            this.squares[this.selected_square].highlight_overlay.classList.remove("selected");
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
            await this.updateState();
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
boardUI.updateState();