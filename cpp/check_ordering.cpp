// g++ -std=c++20 -O2 cpp/check_ordering.cpp -o "$TMPDIR/order" && "$TMPDIR/order"
#include <cassert>
#define main spike_main
#include "spike_64k.cpp"
#undef main

int quiet_score(const char* fen, const char* move) {
    Board b;
    b.fen(fen);
    Ctx x(b, 0);
    MPick picker(b, x, 0, 0, 0);
    int score;
    while (u16 m = picker.next(score, false))
        if (muci(m) == move) return score;
    assert(false && "missing move");
    return 0;
}

// Continuation history of a piece moving to a square at ply 2, seen by the side to move of fen.
int continuation(const char* fen, int piece, int square) {
    Board b;
    b.fen(fen);
    Ctx x(b, 2);
    int i = (piece * 64 + square) ^ x.o;
    return x.r[0][i] + x.r[1][i] + x.r[2][i];
}

int main() {
    init();
    const char *white = "7k/8/8/8/8/8/8/7K w - - 0 1", *black = "7k/8/8/8/8/8/8/7K b - - 0 1";
    mp[0] = P;
    mto[0] = 28;
    mp[1] = N;
    mto[1] = 42;
    uch(2, BI * 64 + 26, 800, 0);
    int learned = continuation(white, BI, 26);
    assert(learned > 0);
    assert(continuation(white, R, 26) == 0);
    mto[0] ^= 56;
    mto[1] ^= 56;
    assert(continuation(black, BI, 26 ^ 56) == learned);
    reset();
    assert(continuation(black, BI, 26 ^ 56) == 0);

    assert(quiet_score("7k/8/8/3p4/4N3/8/8/7K w - - 0 1", "e4g5") > 0);
    assert(quiet_score("7k/8/8/4n3/3P4/8/8/7K b - - 0 1", "e5g4") > 0);
    const char* safe = "7k/8/8/3p2N1/8/8/8/7K w - - 0 1";
    assert(quiet_score(safe, "g5e4") < quiet_score(safe, "g5h3"));
}
