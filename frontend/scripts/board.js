import element from "./utils.js";
import { pieceToImageName } from "./notation.js";

const sounds = {
    move: new Audio("./frontend/sounds/move.mp3"),
    capture: new Audio("./frontend/sounds/capture.mp3"),
    castling: new Audio("./frontend/sounds/castling.mp3"),

    play(name) {
        const sound = this[name];
        sound.currentTime = 0; // if sound were already playing, restart it
        sound.play();
    }
};

for (let sound in sounds) {
    if (sound instanceof Audio) {
        sounds[sound].preload = "auto";
        sounds[sound].load();
    }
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
        this.board_all_data_json = "";
        this.last_move_json = "";
        this.valid_moves_json = "";

        this.squares = [];

        for (let j = 0; j < 8; j++) {
            for (let i = 0; i < 8; i++) {
                const square = this.makeSquareDOM(i, j)
                this.squares.push(square);
                this.board_element.append(square.square_dom);
            }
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

    addHighlightSquare(square_index, highlight) {
        if (square_index < 0 || square_index >= 64) return;
        this.squares[square_index].highlight_overlay.classList.add(highlight);
    }

    removeHighlightSquare(square_index, highlight) {
        if (square_index < 0 || square_index >= 64) return;
        this.squares[square_index].highlight_overlay.classList.remove(highlight);
    }

    // get starting board from server
    async startGame() {
        try {
            const res1 = await fetch(`${this.server_url}/start`);
            const data = await res1.json();
            this.board_json = data;

            const res2 = await fetch(`${this.server_url}/valid-moves`);
            const data2 = await res2.json();
            this.valid_moves_json = data2;

            this.updateState();
        } 
        catch (err) {
            console.error("Failed to fetch board json:", err);
        }
    }

    // respond to user clicking on board
    async clickSquare(square_index) {
        // if no square is currently selected, select this one
        if (this.selected_square === -1) {
            this.selected_square = square_index;
            this.squares[square_index].highlight_overlay.classList.add("selected");
            
            this.freemove_squares = [];
            this.capture_squares = [];

            this.valid_moves_json[this.selected_square].forEach((move_info) => {
                if (move_info["is_capture"]) this.capture_squares.push(move_info["to"]);
                else this.freemove_squares.push(move_info["to"]);
            })

            this.freemove_squares.forEach((square) => {
                this.addHighlightSquare(square, "freemove");
            });
            this.capture_squares.forEach((square) => {
                this.addHighlightSquare(square, "capture");
            });
        }
        
        // otherwise, 2 squares have now been selected, we can make a move
        else {  
            this.freemove_squares.forEach((square) => {
                this.removeHighlightSquare(square, "freemove");
            });
            this.capture_squares.forEach((square) => {
                this.removeHighlightSquare(square, "capture");
            });
            
            let made_move = await this.sendMove(this.selected_square, square_index);
            if (made_move) {
                this.removeHighlightSquare(this.previous_squares[0], "previous");
                this.removeHighlightSquare(this.previous_squares[1], "previous");

                this.previous_squares[0] = this.selected_square;
                this.previous_squares[1] = square_index;

                this.addHighlightSquare(this.previous_squares[0], "previous");
                this.addHighlightSquare(this.previous_squares[1], "previous");

                this.updateState();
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
        const text = await response.json();
        const status = text["status"];

        if (status === "ERROR") {
            console.error("Failed to send move, message from server unclear.");
            return false;
        }
        else if (status === "ILLEGAL") {
            console.log("Invalid move!"); // replace this with some form of audio or visual response (to be added)
            return false;
        }
        else if (status === "SUCCESS") {    
            const move_result_data = JSON.parse(text["move_result_data"]);
            this.last_move_json = move_result_data["move"];
            this.board_all_data_json = move_result_data["board"];
            this.board_json = move_result_data["board"]["pieces"];

            if (this.last_move_json["is_capture"]) sounds.play("capture");
            else if (this.last_move_json["move_type"] === 1 || this.last_move_json["move_type"] === 2) sounds.play("castling");
            else sounds.play("move");

            const res = await fetch(`${this.server_url}/valid-moves`);
            const data = await res.json();
            this.valid_moves_json = data;

            return true;
        }
        else {  
            console.error("Unknown response message: " + status);
            return false;
        }
    }

    // update internal board state and render
    updateState() {
        for (let i = 0; i < 64; i++) {
            let square = this.squares[i];

            if (square.piece !== this.board_json[i]) {
                square.piece = this.board_json[i];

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
}

// create one instance of the board
const boardUI = new BoardUI("board", "http://localhost:8080");
boardUI.startGame();