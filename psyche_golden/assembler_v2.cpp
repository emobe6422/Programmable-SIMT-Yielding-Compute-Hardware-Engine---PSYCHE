#include "assembler_v2.h"

//take in S_CBRANCH_VCCZ and spit out 0x yadda yadda yadda
//separate into mnemonic and everything else

/**
 * SMEM ----------------
 *
 * LOAD_DWORD 0b00000
 * DCACHE_INV 0b00001
 *
 * SOP2 ----------------
 *
 * ADD  0b0000000
 * SUB  0b0000001
 * MUL  0b0000010
 * XOR  0b0000011
 * LSHL 0b0000100
 * LSHR 0b0000101
 * ASHR 0b0000110
 * AND  0b0000111
 * OR   0b0001000
 *
 * SOPK ----------------
 *
 * ADDK 0b00000
 * MULK 0b00001
 * CBRANCH_I_FORK 0b00010
 *
 * SOP1 ----------------
 *
 * CMOV 0b0000000
 * NOT 0b0000001
 * getPC 0b0000010
 * setPC 0b0000011
 * swapPC 0b0000100
 * CBRANCH_JOIN 0b0000101
 * ABS 0b0000110
 *
 * SOPC ----------------
 *
 * CMP_{EQ, LT, GE, LTU, GEU}
 * 0b0000000
 * 0b0000001
 * 0b0000010
 * 0b00000011
 * 0b0000100
 *
 * SOPP ----------------
 *
 * NOP -> 0b0000000
 * ENDPGM -> 0b0000001
 * BRANCH -> 0b0000010
 * CBRANCH_{SCCZ/NZ, VCCZ/NZ, EXECZ/NZ} -> 0b0000011
 * BARRIER -> 0b0000100
 * WAITCNT -> 0b0000101
 * SLEEP -> 0b0000110
 * SETPRIO -> 0b000111
 * ICACHE_INV -> 0b0001000
 */

#include <cstdio>
#include <sstream>
#include <iostream>
#include <unordered_map>
#include <stdexcept>
#include <algorithm>
#include <cctype>

using namespace std;

/**
 * Scalar operand codes (6 bits in SDST, 7 bits in SSRC0/SSRC1)
 *   0 - 58   s0 - s58
 *   59       vcc
 *   60       exec
 *   61       vccz   (source only, read-only status)
 *   62       execz  (source only, read-only status)
 *   63       scc    (source only)
 *   64 - 127 reserved (inline constants / literal later)
 */
constexpr uint32_t NUM_SGPRS  = 59;
constexpr uint32_t CODE_VCC   = 59;
constexpr uint32_t CODE_EXEC  = 60;
constexpr uint32_t CODE_VCCZ  = 61;
constexpr uint32_t CODE_EXECZ = 62;
constexpr uint32_t CODE_SCC   = 63;

/**
 * SOP2 encoding (MSB -> LSB):
 *   [31:27] 10000  [26:20] OP  [19:14] SDST  [13:7] SSRC1  [6:0] SSRC0
 * Assembly order: s_op sdst, ssrc0, ssrc1
 */
constexpr uint32_t SOP2_PREFIX = 0b10000;

static const unordered_map<string, uint32_t> SOP2_OPS = {
    {"s_add_u32",  0b0000000},
    {"s_sub_u32",  0b0000001},
    {"s_mul_i32",  0b0000010},
    {"s_xor_b32",  0b0000011},
    {"s_lshl_b32", 0b0000100},
    {"s_lshr_b32", 0b0000101},
    {"s_ashr_i32", 0b0000110},
    {"s_and_b32",  0b0000111},
    {"s_or_b32",   0b0001000},
};

// Remove leading/trailing whitespace.
static string trim(const string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

// Split on whitespace, dropping empty pieces.
static vector<string> split_ws(const string& s) {
    vector<string> out;
    istringstream in(s);
    string word;
    while (in >> word) out.push_back(word);
    return out;
}

// Step 1: strip ; and // comments, trim, lowercase.
string clean_line(const string& raw) {
    string s = raw;
    size_t cut = min(s.find(';'), s.find("//"));
    if (cut != string::npos) s = s.substr(0, cut);
    s = trim(s);
    transform(s.begin(), s.end(), s.begin(),
              [](unsigned char ch) { return (char)tolower(ch); });
    return s;
}

// Expects a cleaned line: no comment, no label, already trimmed.
Tokens tokenize(const string& line) {
    Tokens t;

    // Step 2: mnemonic is everything up to the first whitespace.
    size_t sp = line.find_first_of(" \t");
    t.mnemonic = line.substr(0, sp);
    if (sp == string::npos) return t;               // no operands, e.g. s_endpgm

    string rest = trim(line.substr(sp));
    if (rest.empty()) return t;

    // s_waitcnt uses space-separated terms with no commas: vmcnt(0) lgkmcnt(0)
    if (t.mnemonic == "s_waitcnt") {
        t.operands = split_ws(rest);
        return t;
    }

    // Step 3: split operands on commas.
    vector<string> pieces;
    size_t start = 0;
    while (true) {
        size_t comma = rest.find(',', start);
        pieces.push_back(trim(rest.substr(start, comma - start)));
        if (comma == string::npos) break;
        start = comma + 1;
    }

    // The last piece may carry trailing modifiers: "0 offen offset:16"
    vector<string> last = split_ws(pieces.back());
    pieces.pop_back();
    if (!last.empty()) {
        pieces.push_back(last[0]);
        t.modifiers.assign(last.begin() + 1, last.end());
    }

    t.operands = pieces;
    return t;
}

// Parses "sN" (N = 0..58). Returns false if s is not an SGPR name.
static bool parse_sgpr(const string& s, uint32_t& index) {
    if (s.size() < 2 || s[0] != 's') return false;
    for (size_t i = 1; i < s.size(); i++)
        if (!isdigit((unsigned char)s[i])) return false;
    unsigned long n = stoul(s.substr(1));
    if (n >= NUM_SGPRS) throw runtime_error("SGPR out of range: " + s);
    index = (uint32_t)n;
    return true;
}

static uint32_t encode_src(const string& s) {
    uint32_t idx;
    if (parse_sgpr(s, idx)) return idx;
    if (s == "vcc")   return CODE_VCC;
    if (s == "exec")  return CODE_EXEC;
    if (s == "vccz")  return CODE_VCCZ;
    if (s == "execz") return CODE_EXECZ;
    if (s == "scc")   return CODE_SCC;
    throw runtime_error("bad source operand: " + s);
}

static uint32_t encode_dst(const string& s) {
    uint32_t idx;
    if (parse_sgpr(s, idx)) return idx;
    if (s == "vcc")  return CODE_VCC;
    if (s == "exec") return CODE_EXEC;
    if (s == "vccz" || s == "execz" || s == "scc")
        throw runtime_error(s + " is read-only and cannot be a destination");
    throw runtime_error("bad destination operand: " + s);
}

vector<uint32_t> assemble_sop2(const Tokens& t) {
    if (t.operands.size() != 3)
        throw runtime_error(t.mnemonic + " expects 3 operands: sdst, ssrc0, ssrc1");
    if (!t.modifiers.empty())
        throw runtime_error(t.mnemonic + " takes no modifiers");

    uint32_t op    = SOP2_OPS.at(t.mnemonic);
    uint32_t sdst  = encode_dst(t.operands[0]);
    uint32_t ssrc0 = encode_src(t.operands[1]);
    uint32_t ssrc1 = encode_src(t.operands[2]);

    uint32_t word = (SOP2_PREFIX << 27)
                  | (op          << 20)
                  | (sdst        << 14)
                  | (ssrc1       << 7)
                  |  ssrc0;
    return {word};
}

Assembled assemble_line(const string& raw) {
    string line = clean_line(raw);
    if (line.empty()) return {};
    Tokens t = tokenize(line);
    if (SOP2_OPS.count(t.mnemonic)) return {"SOP2", assemble_sop2(t)};
    // Add other formats here, e.g.
    // if (SOP1_OPS.count(t.mnemonic)) return {"SOP1", assemble_sop1(t)};
    throw runtime_error("unknown mnemonic: " + t.mnemonic);
}

// Usage: ./assembler_v2 s_add_u32 s3, s1, s2   -> prints the type and hex word(s)
//        ./assembler_v2                         -> prompts for one instruction
int main(int argc, char** argv) {
    string line;
    if (argc > 1) {
        // Rejoin the arguments, since the shell splits the instruction on spaces.
        for (int i = 1; i < argc; i++) {
            if (i > 1) line += ' ';
            line += argv[i];
        }
    } else {
        printf("instruction: ");
        if (!getline(cin, line)) return 1;
    }

    try {
        Assembled a = assemble_line(line);
        if (a.words.empty()) { fprintf(stderr, "no instruction given\n"); return 1; }
        printf("type: %s\n", a.format.c_str());
        for (uint32_t w : a.words) printf("hex:  0x%08X\n", w);
    } catch (const exception& e) {
        fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
    return 0;
}
