import element from "./utils.js";
import { pieceToImageName } from "./notation.js";

const ROWS = 8;
const COLUMNS = 8;

class BoardUI {
    constructor(elementId, serverUrl) {
        this.element = document.getElementById(elementId);
        this.serverUrl = serverUrl;
        this.state = [];
        for (let i = 0; i < ROWS; i++) {
            for (let j = 0; j < COLUMNS; j++) {
                const square = this.makeSquareDOM(i, j)
                this.state.push(square);
                this.element.append(square.square_dom);
            }
        }
    }

    makeSquareDOM(i, j) {
        const square = {    
            square_dom: element("div", "board__square"),
            highlight_dom: element("div", "board__square__highlight"),
            piece: "-",
            piece_img: element("img", "piece"),
            img_update_needed: true
        }

        if ((i + j) % 2 == 1) {
            square.square_dom.classList.add("light");
        }
        else {
            square.square_dom.classList.add("dark");
        }

        square.square_dom.addEventListener("click", () => {
            let square = String.fromCharCode('a'.charCodeAt(0) + j) + (8 - i);
            this.sendSelect(square);
        });

        square.square_dom.append(square.piece_img);
        square.square_dom.append(square.highlight_dom);

        return square;  
    }

    // fetch the full board from the C++ server
    async getBoard() {
        try {
            const res = await fetch(`${this.serverUrl}/board`);
            const text = await res.text();
            this.updateState(text);
        } catch (err) {
            console.error("Failed to fetch board:", err);
        }
    }

    // update internal board state and render
    updateState(boardStr) {
        let board_chars = boardStr.split('');
        for (let i = 0; i < ROWS * COLUMNS; i++) {
            let square = this.state[i];
            if (square.piece !== board_chars[i]) {
                square.piece = board_chars[i];
                square.img_update_needed = true;
            }
        }
        this.renderPieces();
        this.renderHighlights();
    }

    // re-render entire board with new pieces
    renderPieces() {
        for (let i = 0; i < this.state.length; i++) {
            let square = this.state[i];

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

    //render highlights
    async renderHighlights() {
        let res = await fetch(`${this.serverUrl}/highlights`);
        let highlight_string = await res.text();

        // clear existing highlights
        for (let i = 0; i < this.state.length; i++) {
            let square = this.state[i];
            square.highlight_dom.className = "board__square__highlight";
        }

        let categories = highlight_string.split('/');

        for (let i = 0; i < categories.length; i++) {
            let category = categories[i];
            let classname;
            if (i == 0) classname = "selected";
            if (i == 1) classname = "freemove";
            if (i == 2) classname = "capture";
            if (i == 3) classname = "previous";

            if (classname == undefined) continue;

            for (let j = 0; j < 64; j++) {
                if (category[j] == '1') {
                    let square = this.state[j];
                    try {
                        square.highlight_dom.classList.add(classname);
                    }
                    catch (err) {
                        console.error("Failed to load highlight:", err, i, classname);
                    }
                }
            }
        }
    }

    // send the selection of a square to server and refresh the board
    async sendSelect(squareStr) {
        try {   
            await fetch(`${this.serverUrl}/click`, {
                method: "POST",
                body: squareStr
            });
            await this.getBoard();
        } catch (err) {
            console.error("Failed to send move:", err, squareStr);
        }
    }
}

// create one instance of the board
const boardUI = new BoardUI("board", "http://localhost:8080");
boardUI.getBoard();
boardUI.renderPieces();
boardUI.renderHighlights();