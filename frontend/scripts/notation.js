export function pieceToImageName(piece) { 
    if (piece === "-") return null; // empty square

    const isWhite = piece === piece.toUpperCase();
    const color = isWhite ? "w" : "b";
    const type = piece.toUpperCase(); // R, N, B, Q, K, P
    
    return color + type + ".png"; // e.g., wR, bB, wQ
}