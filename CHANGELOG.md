# Changelog

All notable changes to this project will be documented here.

## [0.1.1] - 2026-01-31
### Added
- Basic move generation for all pieces (some rules still incomplete)
- Blocker detection for sliding pieces (rook, bishop, queen)

### Fixed
- Fixed critical bug: removal of pieces (via capture) was not considered in bitboard updates

## [0.1.0] - 2026-01-30
### Added
- Initial prototype of CosmicChess
- Basic board rendering
- King and knight movement
- C++ backend server 