
#include "chess/board/cboard.h"

#include "chess/board/zobrist.h"
#include "chess/core/bitboard.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void print_cboard(CBoard* board)
{
    if (!board) {
        printf("Board is NULL\n");
        return;
    }

    for (int rank = 7; rank >= 0; rank--) {
        for (int file = 0; file < 8; file++) {
            Square square_idx       = rank * 8 + file;
            char piece_char         = '.'; // default for empty square
            Bitboard square_mask_bb = bitboard_square_mask(square_idx);
            if (board->piece_bbs[WHITE][PAWN] & square_mask_bb) {
                piece_char = 'P';
            } else if (board->piece_bbs[WHITE][KNIGHT] & square_mask_bb) {
                piece_char = 'N';
            } else if (board->piece_bbs[WHITE][BISHOP] & square_mask_bb) {
                piece_char = 'B';
            } else if (board->piece_bbs[WHITE][ROOK] & square_mask_bb) {
                piece_char = 'R';
            } else if (board->piece_bbs[WHITE][QUEEN] & square_mask_bb) {
                piece_char = 'Q';
            } else if (board->piece_bbs[WHITE][KING] & square_mask_bb) {
                piece_char = 'K';
            } else if (board->piece_bbs[BLACK][PAWN] & square_mask_bb) {
                piece_char = 'p';
            } else if (board->piece_bbs[BLACK][KNIGHT] & square_mask_bb) {
                piece_char = 'n';
            } else if (board->piece_bbs[BLACK][BISHOP] & square_mask_bb) {
                piece_char = 'b';
            } else if (board->piece_bbs[BLACK][ROOK] & square_mask_bb) {
                piece_char = 'r';
            } else if (board->piece_bbs[BLACK][QUEEN] & square_mask_bb) {
                piece_char = 'q';
            } else if (board->piece_bbs[BLACK][KING] & square_mask_bb) {
                piece_char = 'k';
            }
            printf("%c ", piece_char);
        }
        printf("\n"); // Add newline after each rank
    }
    printf("\n");
    printf("White to move: %s\n", board->side_to_move == WHITE ? "Yes" : "No");
    printf("En passant square: %d\n", board->ep_square);
    printf("Halfmove clock: %d\n", board->half_move_clock);
    printf("Fullmove number: %d\n", board->full_move_number);
    printf("Castling rights: %s%s%s%s\n",
           U8_CHECK_BIT(board->castling_rights, 3) ? "K" : "",
           U8_CHECK_BIT(board->castling_rights, 2) ? "Q" : "",
           U8_CHECK_BIT(board->castling_rights, 1) ? "k" : "",
           U8_CHECK_BIT(board->castling_rights, 0) ? "q" : "");
    printf("Zobrist Key: %llu\n", board->zobrist_key);
}

static bool parse_optional_fen_clock(const char** cursor, uint16_t minimum,
                                     uint16_t* clock)
{
    const char* start = *cursor;
    while (isspace((unsigned char)*start)) {
        ++start;
    }
    if (*start == '\0') {
        *cursor = start;
        return true;
    }
    if (*start < '0' || *start > '9') {
        return false;
    }

    char* end;
    unsigned long value = strtoul(start, &end, 10);
    if (value < minimum || value > UINT16_MAX
        || (*end != '\0' && !isspace((unsigned char)*end))) {
        return false;
    }
    *clock = (uint16_t)value;
    while (isspace((unsigned char)*end)) {
        ++end;
    }
    *cursor = end;
    return true;
}

bool fen_string_to_cboard(const char* fen_string, CBoard* out_board)
{
    CBoard parsed = { .ep_square = NO_SQUARE };
    CBoard* board = &parsed;

    int rank      = 7;
    int file      = 0;
    const char* p = fen_string;
    for (; *p && *p != ' '; ++p) {
        char ch = *p;
        if (ch == '/') {
            if (file != 8 || rank == 0) {
                return false;
            }
            --rank;
            file = 0;
            continue;
        }
        if (file == 8) {
            return false;
        }
        if (ch >= '1' && ch <= '8') {
            file += ch - '0';
            if (file > 8) {
                return false;
            }
            continue;
        }
        Square square_idx       = rank * 8 + file;
        Bitboard square_mask_bb = bitboard_square_mask(square_idx);
        switch (ch) {
        case 'P':
            board->piece_bbs[WHITE][PAWN] |= square_mask_bb;
            board->occupancy_bbs[WHITE] |= square_mask_bb;
            board->piece_at_square[square_idx] = PAWN;
            break;
        case 'N':
            board->piece_bbs[WHITE][KNIGHT] |= square_mask_bb;
            board->occupancy_bbs[WHITE] |= square_mask_bb;
            board->piece_at_square[square_idx] = KNIGHT;
            break;
        case 'B':
            board->piece_bbs[WHITE][BISHOP] |= square_mask_bb;
            board->occupancy_bbs[WHITE] |= square_mask_bb;
            board->piece_at_square[square_idx] = BISHOP;
            break;
        case 'R':
            board->piece_bbs[WHITE][ROOK] |= square_mask_bb;
            board->occupancy_bbs[WHITE] |= square_mask_bb;
            board->piece_at_square[square_idx] = ROOK;
            break;
        case 'Q':
            board->piece_bbs[WHITE][QUEEN] |= square_mask_bb;
            board->occupancy_bbs[WHITE] |= square_mask_bb;
            board->piece_at_square[square_idx] = QUEEN;
            break;
        case 'K':
            board->piece_bbs[WHITE][KING] |= square_mask_bb;
            board->occupancy_bbs[WHITE] |= square_mask_bb;
            board->piece_at_square[square_idx] = KING;
            break;
        case 'p':
            board->piece_bbs[BLACK][PAWN] |= square_mask_bb;
            board->occupancy_bbs[BLACK] |= square_mask_bb;
            board->piece_at_square[square_idx] = PAWN;
            break;
        case 'n':
            board->piece_bbs[BLACK][KNIGHT] |= square_mask_bb;
            board->occupancy_bbs[BLACK] |= square_mask_bb;
            board->piece_at_square[square_idx] = KNIGHT;
            break;
        case 'b':
            board->piece_bbs[BLACK][BISHOP] |= square_mask_bb;
            board->occupancy_bbs[BLACK] |= square_mask_bb;
            board->piece_at_square[square_idx] = BISHOP;
            break;
        case 'r':
            board->piece_bbs[BLACK][ROOK] |= square_mask_bb;
            board->occupancy_bbs[BLACK] |= square_mask_bb;
            board->piece_at_square[square_idx] = ROOK;
            break;
        case 'q':
            board->piece_bbs[BLACK][QUEEN] |= square_mask_bb;
            board->occupancy_bbs[BLACK] |= square_mask_bb;
            board->piece_at_square[square_idx] = QUEEN;
            break;
        case 'k':
            board->piece_bbs[BLACK][KING] |= square_mask_bb;
            board->occupancy_bbs[BLACK] |= square_mask_bb;
            board->piece_at_square[square_idx] = KING;
            break;
        default:
            return false; // Invalid character in piece placement
        }

        file++;
    }
    if (rank != 0 || file != 8 || *p != ' ') {
        return false;
    }

    board->occupancy_bbs[2]
        = board->occupancy_bbs[WHITE] | board->occupancy_bbs[BLACK];

    ++p;

    // side to move
    if (*p != 'w' && *p != 'b') {
        return false; // Invalid side to move character
    }
    board->side_to_move = (*p == 'w') ? WHITE : BLACK;
    p                   = strchr(p, ' ');
    if (!p) {
        return false;
    }
    ++p;

    // castling rights
    if (*p == '-') {
        // no castling
        ++p;
    } else {
        while (*p && *p != ' ') {
            switch (*p) {
            case 'K':
                U8_SET_BIT(board->castling_rights, 3);
                break;
            case 'Q':
                U8_SET_BIT(board->castling_rights, 2);
                break;
            case 'k':
                U8_SET_BIT(board->castling_rights, 1);
                break;
            case 'q':
                U8_SET_BIT(board->castling_rights, 0);
                break;
            default:
                return false; // Invalid castling right character
            }
            ++p;
        }
    }
    if (*p == ' ') {
        ++p;
    }

    // en passant
    if (*p == '-') {
        ++p;
    } else if (*p) {
        char f = *p; // file letter 'a'..'h'
        char r = *(p + 1); // rank char '1'..'8'
        if (f >= 'a' && f <= 'h' && r >= '1' && r <= '8') {
            int ep_file      = f - 'a';
            int ep_rank      = r - '1';
            board->ep_square = ep_rank * 8 + ep_file;
            p += 2;
        } else {
            return false; // Invalid en passant square
        }
    }
    if ((*p != '\0' && !isspace((unsigned char)*p))
        || !parse_optional_fen_clock(&p, 0, &board->half_move_clock)
        || !parse_optional_fen_clock(&p, 1, &board->full_move_number)
        || *p != '\0') {
        return false;
    }
    // ensure exactly one white king and one black king on board
    if (bitboard_popcount(board->piece_bbs[WHITE][KING]) != 1
        || bitboard_popcount(board->piece_bbs[BLACK][KING]) != 1) {
        return false; // Invalid number of kings
    }
    // ensure no pawns on first or last rank
    if ((board->piece_bbs[WHITE][PAWN] & (RANK_1 | RANK_8))
        || (board->piece_bbs[BLACK][PAWN] & (RANK_1 | RANK_8))) {
        return false; // Pawns cannot be on first or last rank
    }

    compute_zobrist_key(board);
    *out_board = parsed;
    return true;
}

char* cboard_to_fen(CBoard* board)
{
    char* fen_string = (char*)malloc(128); // enough space

    char* p          = fen_string;
    for (int rank = 7; rank >= 0; --rank) {
        int rank_empty_count = 0; // reset per rank
        for (int file = 0; file < 8; ++file) {
            int square_idx          = rank * 8 + file;
            Bitboard square_mask_bb = bitboard_square_mask(square_idx);
            char piece_char         = '\0';
            if (board->piece_bbs[WHITE][PAWN] & square_mask_bb) {
                piece_char = 'P';
            } else if (board->piece_bbs[WHITE][KNIGHT] & square_mask_bb) {
                piece_char = 'N';
            } else if (board->piece_bbs[WHITE][BISHOP] & square_mask_bb) {
                piece_char = 'B';
            } else if (board->piece_bbs[WHITE][ROOK] & square_mask_bb) {
                piece_char = 'R';
            } else if (board->piece_bbs[WHITE][QUEEN] & square_mask_bb) {
                piece_char = 'Q';
            } else if (board->piece_bbs[WHITE][KING] & square_mask_bb) {
                piece_char = 'K';
            } else if (board->piece_bbs[BLACK][PAWN] & square_mask_bb) {
                piece_char = 'p';
            } else if (board->piece_bbs[BLACK][KNIGHT] & square_mask_bb) {
                piece_char = 'n';
            } else if (board->piece_bbs[BLACK][BISHOP] & square_mask_bb) {
                piece_char = 'b';
            } else if (board->piece_bbs[BLACK][ROOK] & square_mask_bb) {
                piece_char = 'r';
            } else if (board->piece_bbs[BLACK][QUEEN] & square_mask_bb) {
                piece_char = 'q';
            } else if (board->piece_bbs[BLACK][KING] & square_mask_bb) {
                piece_char = 'k';
            }

            if (piece_char) {
                if (rank_empty_count > 0) {
                    p += snprintf(p, 128 - (size_t)(p - fen_string), "%d",
                                  rank_empty_count);
                    rank_empty_count = 0;
                }
                *p++ = piece_char;
            } else {
                ++rank_empty_count; // increment for empty square
            }
        }

        if (rank_empty_count > 0) {
            p += snprintf(p, 128 - (size_t)(p - fen_string), "%d",
                          rank_empty_count);
        }

        if (rank > 0) {
            *p++ = '/';
        }
    }

    *p++ = ' ';

    // side to move
    *p++ = board->side_to_move == WHITE ? 'w' : 'b';
    *p++ = ' ';

    // castling rights
    bool any = false;
    if (U8_CHECK_BIT(board->castling_rights, 3)) {
        *p++ = 'K';
        any  = true;
    }
    if (U8_CHECK_BIT(board->castling_rights, 2)) {
        *p++ = 'Q';
        any  = true;
    }
    if (U8_CHECK_BIT(board->castling_rights, 1)) {
        *p++ = 'k';
        any  = true;
    }
    if (U8_CHECK_BIT(board->castling_rights, 0)) {
        *p++ = 'q';
        any  = true;
    }
    if (!any) {
        *p++ = '-';
    }
    *p++ = ' ';

    // en passant
    if (board->ep_square != NO_SQUARE) {
        int ep_file = board->ep_square % 8;
        int ep_rank = board->ep_square / 8;
        *p++        = 'a' + ep_file;
        *p++        = '1' + ep_rank;
    } else {
        *p++ = '-';
    }
    *p++ = ' ';

    // halfmove clock and fullmove number
    p += snprintf(p, 128 - (size_t)(p - fen_string), "%u %u",
                  board->half_move_clock, board->full_move_number);

    *p = '\0';
    return fen_string;
}
