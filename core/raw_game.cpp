#include "game.hpp"

class Raw_Game : public Game {
public:
    void displayBoard() {
        for (int i = 0; i < 64; i++) {
            cout << translateNumberToPiece(board.pieces[i]) << " ";
        }
        cout << endl;
    }

    bool valid_square(string& s) {
        if (s.length() != 2) return false;
        if (s[0] < 'a' || s[0] > 'h') return false;
        if (s[1] < '1' || s[1] > '8') return false;
        return true;
    }

    int notation_to_square(string& s) {
        return (7 - (s[1] - '1')) * 8 + (s[0] - 'a');
    }

    bool inputMove() {
        string from_str, to_str;

        cin >> from_str;
        if (!valid_square(from_str)) {
            cout << "";
            return false;
        }

        cin >> to_str;
        if (!valid_square(to_str)) {
            cout << "";
            return false;
        }

        string s = makeMove(notation_to_square(from_str), notation_to_square(to_str)).dump();
        if (s == "\"\"") {
            cout << "";
            return false;
        }

        cout << s;

        return true;
    }

    void run() {
        while (true) {
            regeneratePossibleMoves();
            displayBoard();
            inputMove();
            cout << endl;
        }
    }
};

int main() {
    Raw_Game game;
    game.run();
    return 0;
}