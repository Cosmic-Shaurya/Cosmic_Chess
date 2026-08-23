#include "chess.hpp"
#include "json.hpp"
using json = nlohmann::json;

// this struct stores a board along with a move. it assumes that the given move is valid on said board
struct MoveResult {
public:
    Board board;
    Move move;

    MoveResult(const Board& b, const Move& m) 
        :board(b), move(m) {}

    json getBoardJSON() {
        json message;
        message["pieces"] = json::array();
        for (int i = 0; i < 64; i++) message["pieces"].push_back(translateNumberToPiece(board.pieces[i]));
        int enemy_king_pos = board.is_white_turn ? board.black_king_pos : board.white_king_pos;
        message["is_check"] = !board.isSquareSafe(enemy_king_pos);
        return message;
    }

    json getMoveJSON() {
        json message;
        message["from"] = move.from;
        message["to"] = move.to;
        message["is_capture"] = move.captured_piece != EMPTY;
        message["move_type"] = move.move_type;
        return message;
    }

    json getResultJSON() {
        json message;
        message["board"] = getBoardJSON();
        message["move"] = getMoveJSON();
        return message;
    }

    // move notation method and disambiguation to be added later
};