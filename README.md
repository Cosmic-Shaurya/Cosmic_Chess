# Cosmic Chess
A web-based chess game built from scratch in C++ with a JavaScript-based UI.
The idea is to eventually build a fully functioning multiplayer game, and eventually even a custom chess engine and a bot.
This project is currently a prototype. Many chess rules and features are not yet implemented.

## Current Features
- Turn-based system (white/black alternation) on a single computer
- Piece movement as per chess rules, along with check detection (though en passant, pawn promotion and castling are not yet added)
- Web UI with clickable board
- C++ backend server using httplib

## Planned Features (Short Term)
- En passant
- Pawn promotion
- Castling
- Checkmate and game over indication

## Planned (Long Term)
- Multiplayer networking
- FEN/PGN support
- Bitboard based move generation (currently using naive approach)
- AI player
> These are long-term goals and may change as development progresses.

## Project Structure
- backend/ - C++ server and game logic  
- frontend/ - JavaScript UI, CSS styles, and image assets 

## Why this project?
Built to deeply understand chess engines, game state search, and C++ systems programming.

## Assets
- Chess piece images are royalty-free and used under their respective licenses. They can be freely used within this project.
- cpp-httplib by Yutaka Hirao, licensed under the MIT License.