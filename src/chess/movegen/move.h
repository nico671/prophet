#ifndef PROPHET_MOVE_H
#define PROPHET_MOVE_H

#include "chess/board/cboard.h"
#include "chess/core/chess_types.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// NOTE: move representation adopted from stockfish

/**
 * @brief Move representation using a compact 16-bit encoding.
 *
 * - Bits 0-5 (6 bits): To square
 *
 * - Bits 6-11 (6 bits): From square
 *
 * - Bits 12-13 (2 bits): Promotion piece type for promotion moves
 * (00=Knight, 01=Bishop, 10=Rook, 11=Queen)
 *
 * - Bits 14-15 (2 bits): Move type flags (00=NORMAL, 01=Promotion,
 * 10=En Passant, 11=Castling)
 * @note en passant is only present when a pawn can be captured en passant
 */
typedef uint16_t Move;

/**
 * @struct MoveChanges
 * @brief Record of a change of pieces on a board due to a move
 *
 * @var PieceChange::color
 * Color of changed piece.
 * @var PieceChange::piece
 * Type of changed piece.
 * @var PieceChange::square
 * Square piece was removed from or added to.
 *
 */
typedef struct PieceChange {
    Color color;
    PieceType piece;
    Square square;
} PieceChange;

/**
 * @struct MoveChanges
 * @brief tells NNUE which pieces left which squares and which pieces appeared
 * on which squares for accumulator updates.
 * @var MoveChanges::removed
 * Holds the at most two removed pieces due to some move.
 * @var MoveChanges::added
 * Holds the at most two added pieces due to some move.
 * @var MoveChanges::removed_count
 * pop count of removed list
 * @var MoveChanges::added_count
 * pop count of added list
 */
typedef struct MoveChanges {
    PieceChange removed[2];
    PieceChange added[2];
    uint8_t removed_count;
    uint8_t added_count;
} MoveChanges;

// Special move value representing no move (used as a sentinel)
#define MOVE_NONE ((Move)0xFFFF)

/**
 * @struct MoveList
 * @brief Holds a list of moves along with the number of moves in a list.
 * @var MoveList::moves
 * Contains list of moves. Max 256 moves stored
 * @var MoveList::count
 * Number of moves in movelist
 */
typedef struct MoveList {
    Move moves[256]; // Maximum possible moves in a position
    int count;
} MoveList;

typedef enum MoveType {
    NORMAL = 0,
    // shift 14 bits so that it fits into bits 14-15 of the move
    PROMO      = 1u << 14,
    EN_PASSANT = 2u << 14,
    CASTLE     = 3u << 14
} MoveType;

/**
 * @brief Creates a move with the specified parameters.
 *
 * @param from The starting square of the move.
 * @param to The destination square of the move.
 * @param type The type of the move.
 * @param promo_piece The piece type for promotion moves.
 * @return Move The created move.
 */
Move create_move(Square from, Square to, MoveType type, PieceType promo_piece);

Square move_get_from_square(Move move);

Square move_get_to_square(Move move);

MoveType move_get_move_type(Move move);

PieceType move_get_promotion_piecetype(Move move);

bool move_is_enpassant(Move move);

bool move_is_promotion(Move move);

bool move_is_castling(Move move);

bool move_is_capture(const CBoard* board, Move move);

bool move_is_quiet(const CBoard* board, Move move);

/** @brief Writes a UCI move string to the caller-provided six-byte buffer. */
void move_to_uci_string(Move move, char out[6]);

/** @brief Parses a legal UCI move in @p board, or returns MOVE_NONE. */
Move move_from_uci_string(const CBoard* board, const char* move_str,
                          char* error_buf, size_t error_buf_size);
/**
 * @struct UndoInfo
 * @brief Structure to store information needed to undo a move on the
 * chess board.
 *
 * - type of piece captured (if any)
 *
 * - square where the captured piece was (if any)
 *
 * - previous en passant square
 *
 * - previous halfmove clock for the fifty-move rule
 *
 * - previous castling rights, and the previous Zobrist hash key.
 */
typedef struct UndoInfo {
    PieceType captured_piecetype; // What was captured (NO_PIECE if none)
    Square captured_square; // Where the captured piece was (NO_SQUARE
    // if none)
    uint8_t previous_ep_square; // Previous en passant square (or
    // NO_SQUARE)
    uint16_t previous_halfmove_clock; // Previous 50-move counter
    uint8_t previous_castling_rights; // 0..15 bitfield
    uint64_t previous_zobrist_key; // Zobrist key before the move was
                                   // made (used for undoing the move)
} UndoInfo;

#endif // PROPHET_MOVE_H
