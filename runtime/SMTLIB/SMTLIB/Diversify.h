#include <bitset>
#include <cstdint>
#include <cstdlib>

#define NEW_SWITCH_ENCODING 0
#define NEW_BIT_LEVEL_ENCODING 1

extern unsigned int DIVERSITY_RAND_SEED;
extern float DIVERSITY_PROBABILITY;
static int DIVERSIFY_RAND_THRESHOLD;
const static int RAND_BUFFER_SIZE=100000;
static int RAND_BUFFER[RAND_BUFFER_SIZE];
static int RAND_BUFFER_INDEX=0;

void __attribute__((constructor)) diversity_init() {
    fprintf(stderr, "[SMTLIB - DIVERSIFY] Initializing srand with seed %u\n", DIVERSITY_RAND_SEED);
    fprintf(stderr, "[SMTLIB - DIVERSIFY] Initializing DIVERSITY_PROBABILITY with %f\n", DIVERSITY_PROBABILITY);
    srand(DIVERSITY_RAND_SEED);
    DIVERSIFY_RAND_THRESHOLD = RAND_MAX * DIVERSITY_PROBABILITY;
    fprintf(stderr, "[SMTLIB - DIVERSIFY] Initializing DIVERSIFY_RAND_THRESHOLD with %i\n", DIVERSIFY_RAND_THRESHOLD);
    for (int i=0; i < RAND_BUFFER_SIZE; i++){
        RAND_BUFFER[i] = rand();
    }
}

#if NEW_SWITCH_ENCODING

#define DIVERSIFY_FP_BYTE(BYTE)     { \
            switch (BYTE) { \
                case 0: break; \ 
                case 1: break; \ 
                case 2: break; \ 
                case 3: break; \ 
                case 4: break; \ 
                case 5: break; \ 
                case 6: break; \ 
                case 7: break; \ 
                case 8: break; \ 
                case 9: break; \ 
                case 10: break; \ 
                case 11: break; \ 
                case 12: break; \ 
                case 13: break; \ 
                case 14: break; \ 
                case 15: break; \ 
                case 16: break; \ 
                case 17: break; \ 
                case 18: break; \ 
                case 19: break; \ 
                case 20: break; \ 
                case 21: break; \ 
                case 22: break; \ 
                case 23: break; \ 
                case 24: break; \ 
                case 25: break; \ 
                case 26: break; \ 
                case 27: break; \ 
                case 28: break; \ 
                case 29: break; \ 
                case 30: break; \ 
                case 31: break; \ 
                case 32: break; \ 
                case 33: break; \ 
                case 34: break; \ 
                case 35: break; \ 
                case 36: break; \ 
                case 37: break; \ 
                case 38: break; \ 
                case 39: break; \ 
                case 40: break; \ 
                case 41: break; \ 
                case 42: break; \ 
                case 43: break; \ 
                case 44: break; \ 
                case 45: break; \ 
                case 46: break; \ 
                case 47: break; \ 
                case 48: break; \ 
                case 49: break; \ 
                case 50: break; \ 
                case 51: break; \ 
                case 52: break; \ 
                case 53: break; \ 
                case 54: break; \ 
                case 55: break; \ 
                case 56: break; \ 
                case 57: break; \ 
                case 58: break; \ 
                case 59: break; \ 
                case 60: break; \ 
                case 61: break; \ 
                case 62: break; \ 
                case 63: break; \ 
                case 64: break; \ 
                case 65: break; \ 
                case 66: break; \ 
                case 67: break; \ 
                case 68: break; \ 
                case 69: break; \ 
                case 70: break; \ 
                case 71: break; \ 
                case 72: break; \ 
                case 73: break; \ 
                case 74: break; \ 
                case 75: break; \ 
                case 76: break; \ 
                case 77: break; \ 
                case 78: break; \ 
                case 79: break; \ 
                case 80: break; \ 
                case 81: break; \ 
                case 82: break; \ 
                case 83: break; \ 
                case 84: break; \ 
                case 85: break; \ 
                case 86: break; \ 
                case 87: break; \ 
                case 88: break; \ 
                case 89: break; \ 
                case 90: break; \ 
                case 91: break; \ 
                case 92: break; \ 
                case 93: break; \ 
                case 94: break; \ 
                case 95: break; \ 
                case 96: break; \ 
                case 97: break; \ 
                case 98: break; \ 
                case 99: break; \ 
                case 100: break; \ 
                case 101: break; \ 
                case 102: break; \ 
                case 103: break; \ 
                case 104: break; \ 
                case 105: break; \ 
                case 106: break; \ 
                case 107: break; \ 
                case 108: break; \ 
                case 109: break; \ 
                case 110: break; \ 
                case 111: break; \ 
                case 112: break; \ 
                case 113: break; \ 
                case 114: break; \ 
                case 115: break; \ 
                case 116: break; \ 
                case 117: break; \ 
                case 118: break; \ 
                case 119: break; \ 
                case 120: break; \ 
                case 121: break; \ 
                case 122: break; \ 
                case 123: break; \ 
                case 124: break; \ 
                case 125: break; \ 
                case 126: break; \ 
                case 127: break; \ 
                case 128: break; \ 
                case 129: break; \ 
                case 130: break; \ 
                case 131: break; \ 
                case 132: break; \ 
                case 133: break; \ 
                case 134: break; \ 
                case 135: break; \ 
                case 136: break; \ 
                case 137: break; \ 
                case 138: break; \ 
                case 139: break; \ 
                case 140: break; \ 
                case 141: break; \ 
                case 142: break; \ 
                case 143: break; \ 
                case 144: break; \ 
                case 145: break; \ 
                case 146: break; \ 
                case 147: break; \ 
                case 148: break; \ 
                case 149: break; \ 
                case 150: break; \ 
                case 151: break; \ 
                case 152: break; \ 
                case 153: break; \ 
                case 154: break; \ 
                case 155: break; \ 
                case 156: break; \ 
                case 157: break; \ 
                case 158: break; \ 
                case 159: break; \ 
                case 160: break; \ 
                case 161: break; \ 
                case 162: break; \ 
                case 163: break; \ 
                case 164: break; \ 
                case 165: break; \ 
                case 166: break; \ 
                case 167: break; \ 
                case 168: break; \ 
                case 169: break; \ 
                case 170: break; \ 
                case 171: break; \ 
                case 172: break; \ 
                case 173: break; \ 
                case 174: break; \ 
                case 175: break; \ 
                case 176: break; \ 
                case 177: break; \ 
                case 178: break; \ 
                case 179: break; \ 
                case 180: break; \ 
                case 181: break; \ 
                case 182: break; \ 
                case 183: break; \ 
                case 184: break; \ 
                case 185: break; \ 
                case 186: break; \ 
                case 187: break; \ 
                case 188: break; \ 
                case 189: break; \ 
                case 190: break; \ 
                case 191: break; \ 
                case 192: break; \ 
                case 193: break; \ 
                case 194: break; \ 
                case 195: break; \ 
                case 196: break; \ 
                case 197: break; \ 
                case 198: break; \ 
                case 199: break; \ 
                case 200: break; \ 
                case 201: break; \ 
                case 202: break; \ 
                case 203: break; \ 
                case 204: break; \ 
                case 205: break; \ 
                case 206: break; \ 
                case 207: break; \ 
                case 208: break; \ 
                case 209: break; \ 
                case 210: break; \ 
                case 211: break; \ 
                case 212: break; \ 
                case 213: break; \ 
                case 214: break; \ 
                case 215: break; \ 
                case 216: break; \ 
                case 217: break; \ 
                case 218: break; \ 
                case 219: break; \ 
                case 220: break; \ 
                case 221: break; \ 
                case 222: break; \ 
                case 223: break; \ 
                case 224: break; \ 
                case 225: break; \ 
                case 226: break; \ 
                case 227: break; \ 
                case 228: break; \ 
                case 229: break; \ 
                case 230: break; \ 
                case 231: break; \ 
                case 232: break; \ 
                case 233: break; \ 
                case 234: break; \ 
                case 235: break; \ 
                case 236: break; \ 
                case 237: break; \ 
                case 238: break; \ 
                case 239: break; \ 
                case 240: break; \ 
                case 241: break; \ 
                case 242: break; \ 
                case 243: break; \ 
                case 244: break; \ 
                case 245: break; \ 
                case 246: break; \ 
                case 247: break; \ 
                case 248: break; \ 
                case 249: break; \ 
                case 250: break; \ 
                case 251: break; \ 
                case 252: break; \ 
                case 253: break; \ 
                case 254: break; \ 
                case 255: break; \ 
            } \
    }

#define DIVERSIFY_FLOAT(F)  { \
                                uint64_t buffer = F.getRawBits(); \
                                DIVERSIFY_FP_BYTE((buffer >> 0)  & 0xFF) \ 
                                DIVERSIFY_FP_BYTE((buffer >> 8)  & 0xFF) \ 
                                DIVERSIFY_FP_BYTE((buffer >> 16) & 0xFF) \ 
                                DIVERSIFY_FP_BYTE((buffer >> 24) & 0xFF) \ 
                                DIVERSIFY_FP_BYTE((buffer >> 32) & 0xFF) \ 
                                DIVERSIFY_FP_BYTE((buffer >> 40) & 0xFF) \ 
                                DIVERSIFY_FP_BYTE((buffer >> 48) & 0xFF) \ 
                                DIVERSIFY_FP_BYTE((buffer >> 56) & 0xFF) \ 
                            }

#define DIVERSIFY_BV_BYTE_NO_CHECK(BYTE)     { \
            switch (BYTE) { \
                case 0: break; \ 
                case 1: break; \ 
                case 2: break; \ 
                case 3: break; \ 
                case 4: break; \ 
                case 5: break; \ 
                case 6: break; \ 
                case 7: break; \ 
                case 8: break; \ 
                case 9: break; \ 
                case 10: break; \ 
                case 11: break; \ 
                case 12: break; \ 
                case 13: break; \ 
                case 14: break; \ 
                case 15: break; \ 
                case 16: break; \ 
                case 17: break; \ 
                case 18: break; \ 
                case 19: break; \ 
                case 20: break; \ 
                case 21: break; \ 
                case 22: break; \ 
                case 23: break; \ 
                case 24: break; \ 
                case 25: break; \ 
                case 26: break; \ 
                case 27: break; \ 
                case 28: break; \ 
                case 29: break; \ 
                case 30: break; \ 
                case 31: break; \ 
                case 32: break; \ 
                case 33: break; \ 
                case 34: break; \ 
                case 35: break; \ 
                case 36: break; \ 
                case 37: break; \ 
                case 38: break; \ 
                case 39: break; \ 
                case 40: break; \ 
                case 41: break; \ 
                case 42: break; \ 
                case 43: break; \ 
                case 44: break; \ 
                case 45: break; \ 
                case 46: break; \ 
                case 47: break; \ 
                case 48: break; \ 
                case 49: break; \ 
                case 50: break; \ 
                case 51: break; \ 
                case 52: break; \ 
                case 53: break; \ 
                case 54: break; \ 
                case 55: break; \ 
                case 56: break; \ 
                case 57: break; \ 
                case 58: break; \ 
                case 59: break; \ 
                case 60: break; \ 
                case 61: break; \ 
                case 62: break; \ 
                case 63: break; \ 
                case 64: break; \ 
                case 65: break; \ 
                case 66: break; \ 
                case 67: break; \ 
                case 68: break; \ 
                case 69: break; \ 
                case 70: break; \ 
                case 71: break; \ 
                case 72: break; \ 
                case 73: break; \ 
                case 74: break; \ 
                case 75: break; \ 
                case 76: break; \ 
                case 77: break; \ 
                case 78: break; \ 
                case 79: break; \ 
                case 80: break; \ 
                case 81: break; \ 
                case 82: break; \ 
                case 83: break; \ 
                case 84: break; \ 
                case 85: break; \ 
                case 86: break; \ 
                case 87: break; \ 
                case 88: break; \ 
                case 89: break; \ 
                case 90: break; \ 
                case 91: break; \ 
                case 92: break; \ 
                case 93: break; \ 
                case 94: break; \ 
                case 95: break; \ 
                case 96: break; \ 
                case 97: break; \ 
                case 98: break; \ 
                case 99: break; \ 
                case 100: break; \ 
                case 101: break; \ 
                case 102: break; \ 
                case 103: break; \ 
                case 104: break; \ 
                case 105: break; \ 
                case 106: break; \ 
                case 107: break; \ 
                case 108: break; \ 
                case 109: break; \ 
                case 110: break; \ 
                case 111: break; \ 
                case 112: break; \ 
                case 113: break; \ 
                case 114: break; \ 
                case 115: break; \ 
                case 116: break; \ 
                case 117: break; \ 
                case 118: break; \ 
                case 119: break; \ 
                case 120: break; \ 
                case 121: break; \ 
                case 122: break; \ 
                case 123: break; \ 
                case 124: break; \ 
                case 125: break; \ 
                case 126: break; \ 
                case 127: break; \ 
                case 128: break; \ 
                case 129: break; \ 
                case 130: break; \ 
                case 131: break; \ 
                case 132: break; \ 
                case 133: break; \ 
                case 134: break; \ 
                case 135: break; \ 
                case 136: break; \ 
                case 137: break; \ 
                case 138: break; \ 
                case 139: break; \ 
                case 140: break; \ 
                case 141: break; \ 
                case 142: break; \ 
                case 143: break; \ 
                case 144: break; \ 
                case 145: break; \ 
                case 146: break; \ 
                case 147: break; \ 
                case 148: break; \ 
                case 149: break; \ 
                case 150: break; \ 
                case 151: break; \ 
                case 152: break; \ 
                case 153: break; \ 
                case 154: break; \ 
                case 155: break; \ 
                case 156: break; \ 
                case 157: break; \ 
                case 158: break; \ 
                case 159: break; \ 
                case 160: break; \ 
                case 161: break; \ 
                case 162: break; \ 
                case 163: break; \ 
                case 164: break; \ 
                case 165: break; \ 
                case 166: break; \ 
                case 167: break; \ 
                case 168: break; \ 
                case 169: break; \ 
                case 170: break; \ 
                case 171: break; \ 
                case 172: break; \ 
                case 173: break; \ 
                case 174: break; \ 
                case 175: break; \ 
                case 176: break; \ 
                case 177: break; \ 
                case 178: break; \ 
                case 179: break; \ 
                case 180: break; \ 
                case 181: break; \ 
                case 182: break; \ 
                case 183: break; \ 
                case 184: break; \ 
                case 185: break; \ 
                case 186: break; \ 
                case 187: break; \ 
                case 188: break; \ 
                case 189: break; \ 
                case 190: break; \ 
                case 191: break; \ 
                case 192: break; \ 
                case 193: break; \ 
                case 194: break; \ 
                case 195: break; \ 
                case 196: break; \ 
                case 197: break; \ 
                case 198: break; \ 
                case 199: break; \ 
                case 200: break; \ 
                case 201: break; \ 
                case 202: break; \ 
                case 203: break; \ 
                case 204: break; \ 
                case 205: break; \ 
                case 206: break; \ 
                case 207: break; \ 
                case 208: break; \ 
                case 209: break; \ 
                case 210: break; \ 
                case 211: break; \ 
                case 212: break; \ 
                case 213: break; \ 
                case 214: break; \ 
                case 215: break; \ 
                case 216: break; \ 
                case 217: break; \ 
                case 218: break; \ 
                case 219: break; \ 
                case 220: break; \ 
                case 221: break; \ 
                case 222: break; \ 
                case 223: break; \ 
                case 224: break; \ 
                case 225: break; \ 
                case 226: break; \ 
                case 227: break; \ 
                case 228: break; \ 
                case 229: break; \ 
                case 230: break; \ 
                case 231: break; \ 
                case 232: break; \ 
                case 233: break; \ 
                case 234: break; \ 
                case 235: break; \ 
                case 236: break; \ 
                case 237: break; \ 
                case 238: break; \ 
                case 239: break; \ 
                case 240: break; \ 
                case 241: break; \ 
                case 242: break; \ 
                case 243: break; \ 
                case 244: break; \ 
                case 245: break; \ 
                case 246: break; \ 
                case 247: break; \ 
                case 248: break; \ 
                case 249: break; \ 
                case 250: break; \ 
                case 251: break; \ 
                case 252: break; \ 
                case 253: break; \ 
                case 254: break; \ 
                case 255: break; \ 
            } \
    }

#define DIVERSIFY_BV_BYTE(BASE_ADDRESS, SIZE, BYTE_POS)     { \
        if (BYTE_POS < SIZE) { \
            uint8_t byte = BASE_ADDRESS[BYTE_POS]; \
            switch (byte) { \
                case 0: break; \ 
                case 1: break; \ 
                case 2: break; \ 
                case 3: break; \ 
                case 4: break; \ 
                case 5: break; \ 
                case 6: break; \ 
                case 7: break; \ 
                case 8: break; \ 
                case 9: break; \ 
                case 10: break; \ 
                case 11: break; \ 
                case 12: break; \ 
                case 13: break; \ 
                case 14: break; \ 
                case 15: break; \ 
                case 16: break; \ 
                case 17: break; \ 
                case 18: break; \ 
                case 19: break; \ 
                case 20: break; \ 
                case 21: break; \ 
                case 22: break; \ 
                case 23: break; \ 
                case 24: break; \ 
                case 25: break; \ 
                case 26: break; \ 
                case 27: break; \ 
                case 28: break; \ 
                case 29: break; \ 
                case 30: break; \ 
                case 31: break; \ 
                case 32: break; \ 
                case 33: break; \ 
                case 34: break; \ 
                case 35: break; \ 
                case 36: break; \ 
                case 37: break; \ 
                case 38: break; \ 
                case 39: break; \ 
                case 40: break; \ 
                case 41: break; \ 
                case 42: break; \ 
                case 43: break; \ 
                case 44: break; \ 
                case 45: break; \ 
                case 46: break; \ 
                case 47: break; \ 
                case 48: break; \ 
                case 49: break; \ 
                case 50: break; \ 
                case 51: break; \ 
                case 52: break; \ 
                case 53: break; \ 
                case 54: break; \ 
                case 55: break; \ 
                case 56: break; \ 
                case 57: break; \ 
                case 58: break; \ 
                case 59: break; \ 
                case 60: break; \ 
                case 61: break; \ 
                case 62: break; \ 
                case 63: break; \ 
                case 64: break; \ 
                case 65: break; \ 
                case 66: break; \ 
                case 67: break; \ 
                case 68: break; \ 
                case 69: break; \ 
                case 70: break; \ 
                case 71: break; \ 
                case 72: break; \ 
                case 73: break; \ 
                case 74: break; \ 
                case 75: break; \ 
                case 76: break; \ 
                case 77: break; \ 
                case 78: break; \ 
                case 79: break; \ 
                case 80: break; \ 
                case 81: break; \ 
                case 82: break; \ 
                case 83: break; \ 
                case 84: break; \ 
                case 85: break; \ 
                case 86: break; \ 
                case 87: break; \ 
                case 88: break; \ 
                case 89: break; \ 
                case 90: break; \ 
                case 91: break; \ 
                case 92: break; \ 
                case 93: break; \ 
                case 94: break; \ 
                case 95: break; \ 
                case 96: break; \ 
                case 97: break; \ 
                case 98: break; \ 
                case 99: break; \ 
                case 100: break; \ 
                case 101: break; \ 
                case 102: break; \ 
                case 103: break; \ 
                case 104: break; \ 
                case 105: break; \ 
                case 106: break; \ 
                case 107: break; \ 
                case 108: break; \ 
                case 109: break; \ 
                case 110: break; \ 
                case 111: break; \ 
                case 112: break; \ 
                case 113: break; \ 
                case 114: break; \ 
                case 115: break; \ 
                case 116: break; \ 
                case 117: break; \ 
                case 118: break; \ 
                case 119: break; \ 
                case 120: break; \ 
                case 121: break; \ 
                case 122: break; \ 
                case 123: break; \ 
                case 124: break; \ 
                case 125: break; \ 
                case 126: break; \ 
                case 127: break; \ 
                case 128: break; \ 
                case 129: break; \ 
                case 130: break; \ 
                case 131: break; \ 
                case 132: break; \ 
                case 133: break; \ 
                case 134: break; \ 
                case 135: break; \ 
                case 136: break; \ 
                case 137: break; \ 
                case 138: break; \ 
                case 139: break; \ 
                case 140: break; \ 
                case 141: break; \ 
                case 142: break; \ 
                case 143: break; \ 
                case 144: break; \ 
                case 145: break; \ 
                case 146: break; \ 
                case 147: break; \ 
                case 148: break; \ 
                case 149: break; \ 
                case 150: break; \ 
                case 151: break; \ 
                case 152: break; \ 
                case 153: break; \ 
                case 154: break; \ 
                case 155: break; \ 
                case 156: break; \ 
                case 157: break; \ 
                case 158: break; \ 
                case 159: break; \ 
                case 160: break; \ 
                case 161: break; \ 
                case 162: break; \ 
                case 163: break; \ 
                case 164: break; \ 
                case 165: break; \ 
                case 166: break; \ 
                case 167: break; \ 
                case 168: break; \ 
                case 169: break; \ 
                case 170: break; \ 
                case 171: break; \ 
                case 172: break; \ 
                case 173: break; \ 
                case 174: break; \ 
                case 175: break; \ 
                case 176: break; \ 
                case 177: break; \ 
                case 178: break; \ 
                case 179: break; \ 
                case 180: break; \ 
                case 181: break; \ 
                case 182: break; \ 
                case 183: break; \ 
                case 184: break; \ 
                case 185: break; \ 
                case 186: break; \ 
                case 187: break; \ 
                case 188: break; \ 
                case 189: break; \ 
                case 190: break; \ 
                case 191: break; \ 
                case 192: break; \ 
                case 193: break; \ 
                case 194: break; \ 
                case 195: break; \ 
                case 196: break; \ 
                case 197: break; \ 
                case 198: break; \ 
                case 199: break; \ 
                case 200: break; \ 
                case 201: break; \ 
                case 202: break; \ 
                case 203: break; \ 
                case 204: break; \ 
                case 205: break; \ 
                case 206: break; \ 
                case 207: break; \ 
                case 208: break; \ 
                case 209: break; \ 
                case 210: break; \ 
                case 211: break; \ 
                case 212: break; \ 
                case 213: break; \ 
                case 214: break; \ 
                case 215: break; \ 
                case 216: break; \ 
                case 217: break; \ 
                case 218: break; \ 
                case 219: break; \ 
                case 220: break; \ 
                case 221: break; \ 
                case 222: break; \ 
                case 223: break; \ 
                case 224: break; \ 
                case 225: break; \ 
                case 226: break; \ 
                case 227: break; \ 
                case 228: break; \ 
                case 229: break; \ 
                case 230: break; \ 
                case 231: break; \ 
                case 232: break; \ 
                case 233: break; \ 
                case 234: break; \ 
                case 235: break; \ 
                case 236: break; \ 
                case 237: break; \ 
                case 238: break; \ 
                case 239: break; \ 
                case 240: break; \ 
                case 241: break; \ 
                case 242: break; \ 
                case 243: break; \ 
                case 244: break; \ 
                case 245: break; \ 
                case 246: break; \ 
                case 247: break; \ 
                case 248: break; \ 
                case 249: break; \ 
                case 250: break; \ 
                case 251: break; \ 
                case 252: break; \ 
                case 253: break; \ 
                case 254: break; \ 
                case 255: break; \ 
            } \
        } \
    }

    #define DIVERSIFY_BOOL(BOOL) { \
                                        switch ((uint8_t)BOOL){ \
                                            case true: \
                                                break; \
                                            case false: \
                                                break; \
                                        } \
                                    } 

#define DIVERSIFY_BV(BV) { \
    const BufferRef<uint8_t> buffer = BV.getBuffer(); \
    constexpr uint64_t size = decltype(BV)::size; \
    const uint8_t* baseAddress = buffer.get(); \
    switch (size){ \ 
        case 1: {DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[0]) } break; \
        case 2: {DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[0]) DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[1]) } break; \
        case 4: {DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[0]) DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[1]) DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[2]) DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[3]) } break; \
        case 8: {DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[0]) DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[1]) DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[2]) DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[3]) DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[4]) DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[5]) DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[6]) DIVERSIFY_BV_BYTE_NO_CHECK(baseAddress[7]) } break; \
        case 3: \ 
        case 5: \ 
        case 6: \ 
        case 7: \ 
        case 9: \ 
        case 10: \ 
        case 11: \ 
        case 12: \ 
        case 13: \ 
        case 14: \ 
        case 15: \ 
        case 16: \ 
        case 17: \ 
        case 18: \ 
        case 19: \ 
        case 20: \ 
        case 21: \ 
        case 22: \ 
        case 23: \ 
        case 24: \ 
        case 25: \ 
        case 26: \ 
        case 27: \ 
        case 28: \ 
        case 29: \ 
        case 30: \ 
        case 31: \ 
        case 32: \ 
        case 33: \ 
        case 34: \ 
        case 35: \ 
        case 36: \ 
        case 37: \ 
        case 38: \ 
        case 39: \ 
        case 40: \ 
        case 41: \ 
        case 42: \ 
        case 43: \ 
        case 44: \ 
        case 45: \ 
        case 46: \ 
        case 47: \ 
        case 48: \ 
        case 49: \ 
        case 50: \ 
        case 51: \ 
        case 52: \ 
        case 53: \ 
        case 54: \ 
        case 55: \ 
        case 56: \ 
        case 57: \ 
        case 58: \ 
        case 59: \ 
        case 60: \ 
        case 61: \ 
        case 62: \ 
        case 63: \ 
        { \
            DIVERSIFY_BV_BYTE(baseAddress, size, 0) \
            DIVERSIFY_BV_BYTE(baseAddress, size, 1) \
            DIVERSIFY_BV_BYTE(baseAddress, size, 2) \
            DIVERSIFY_BV_BYTE(baseAddress, size, 3) \
            DIVERSIFY_BV_BYTE(baseAddress, size, 4) \
            DIVERSIFY_BV_BYTE(baseAddress, size, 5) \
            DIVERSIFY_BV_BYTE(baseAddress, size, 6) \
            DIVERSIFY_BV_BYTE(baseAddress, size, 7) \
            if (size > 8) {                         \
                DIVERSIFY_BV_BYTE(baseAddress, size, 8) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 9) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 10) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 11) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 12) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 13) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 14) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 15) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 16) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 17) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 18) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 19) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 20) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 21) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 22) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 23) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 24) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 25) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 26) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 27) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 28) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 29) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 30) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 31) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 32) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 33) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 34) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 35) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 36) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 37) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 38) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 39) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 40) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 41) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 42) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 43) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 44) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 45) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 46) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 47) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 48) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 49) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 50) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 51) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 52) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 53) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 54) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 55) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 56) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 57) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 58) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 59) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 60) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 61) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 62) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 63) \
            } \
        } \
    } \
}

#else

    #if NEW_BIT_LEVEL_ENCODING

        #define DIVERSIFY_BIT(VALUE, POS)  { \
                                                    if ((VALUE & (1L << POS)) != 0) {}\
                                                } 

        #define DIVERSIFY_BIT_TRUE(VALUE, POS)  { \
                                                    if ((VALUE & (1L << POS)) != 0) {}\
                                                } 

        #define DIVERSIFY_BIT_FALSE(VALUE, POS)  { \
                                                    if ((VALUE & (1L << POS)) == 0) {}\
                                                }

        #define DIVERSIFY_BV_BYTE(BASE_ADDRESS, SIZE, BYTE_POS)     { \
                if (BYTE_POS < SIZE) { \
                    uint8_t byte = BASE_ADDRESS[BYTE_POS]; \
                    DIVERSIFY_BIT(byte, 0); \
                    DIVERSIFY_BIT(byte, 1); \
                    DIVERSIFY_BIT(byte, 2); \
                    DIVERSIFY_BIT(byte, 3); \
                    DIVERSIFY_BIT(byte, 4); \
                    DIVERSIFY_BIT(byte, 5); \
                    DIVERSIFY_BIT(byte, 6); \
                    DIVERSIFY_BIT(byte, 7); \
                } \
            }
        
        #define DIVERSIFY_BV_BYTE_PREFER(BASE_ADDRESS, SIZE, BYTE_POS, prefer, need)     { \
                if (BYTE_POS < SIZE) { \
                    uint8_t byte = BASE_ADDRESS[BYTE_POS]; \
                    if ((need >> 0) & 1) { \
                        if ((prefer >> 0) & 1) { \
                        DIVERSIFY_BIT_TRUE(byte, 0); \
                        } else { \
                            DIVERSIFY_BIT_FALSE(byte, 0); \
                        } \
                    }\
                    if ((need >> 1) & 1) { \
                        if ((prefer >> 1) & 1) { \
                            DIVERSIFY_BIT_TRUE(byte, 1); \
                        } else { \
                            DIVERSIFY_BIT_FALSE(byte, 1); \
                        } \
                    }\
                    if ((need >> 2) & 1) { \
                        if ((prefer >> 2) & 1) { \
                            DIVERSIFY_BIT_TRUE(byte, 2); \
                        } else { \
                            DIVERSIFY_BIT_FALSE(byte, 2); \
                        } \
                    }\
                    if ((need >> 3) & 1) { \
                        if ((prefer >> 3) & 1) { \
                            DIVERSIFY_BIT_TRUE(byte, 3); \
                        } else { \
                            DIVERSIFY_BIT_FALSE(byte, 3); \
                        } \
                    }\
                    if ((need >> 4) & 1) { \
                        if ((prefer >> 4) & 1) { \
                            DIVERSIFY_BIT_TRUE(byte, 4); \
                        } else { \
                            DIVERSIFY_BIT_FALSE(byte, 4); \
                        } \
                    }\
                    if ((need >> 5) & 1) { \
                        if ((prefer >> 5) & 1) { \
                            DIVERSIFY_BIT_TRUE(byte, 5); \
                        } else { \
                            DIVERSIFY_BIT_FALSE(byte, 5); \
                        } \
                    }\
                    if ((need >> 6) & 1) { \
                        if ((prefer >> 6) & 1) { \
                            DIVERSIFY_BIT_TRUE(byte, 6); \
                        } else { \
                            DIVERSIFY_BIT_FALSE(byte, 6); \
                        } \
                    }\
                    if ((need >> 7) & 1) { \
                        if ((prefer >> 7) & 1) { \
                            DIVERSIFY_BIT_TRUE(byte, 7); \
                        } else { \
                            DIVERSIFY_BIT_FALSE(byte, 7); \
                        } \
                    }\
                } \
            }

        #define DIVERSIFY_BV_BYTE_UNCHECKED(BASE_ADDRESS, BYTE_POS)     { \
                uint8_t byte = BASE_ADDRESS[BYTE_POS]; \
                DIVERSIFY_BIT(byte, 0); \
                DIVERSIFY_BIT(byte, 1); \
                DIVERSIFY_BIT(byte, 2); \
                DIVERSIFY_BIT(byte, 3); \
                DIVERSIFY_BIT(byte, 4); \
                DIVERSIFY_BIT(byte, 5); \
                DIVERSIFY_BIT(byte, 6); \
                DIVERSIFY_BIT(byte, 7); \
            }
        
        #define DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(BASE_ADDRESS, BYTE_POS, prefer, need)     { \
                uint8_t byte = BASE_ADDRESS[BYTE_POS]; \
                if ((need >> 0) & 1) { \
                    if ((prefer >> 0) & 1) { \
                        DIVERSIFY_BIT_TRUE(byte, 0); \
                    } else { \
                        DIVERSIFY_BIT_FALSE(byte, 0); \
                    } \
                }\
                if ((need >> 1) & 1) { \
                    if ((prefer >> 1) & 1) { \
                        DIVERSIFY_BIT_TRUE(byte, 1); \
                    } else { \
                        DIVERSIFY_BIT_FALSE(byte, 1); \
                    } \
                }\
                if ((need >> 2) & 1) { \
                    if ((prefer >> 2) & 1) { \
                        DIVERSIFY_BIT_TRUE(byte, 2); \
                    } else { \
                        DIVERSIFY_BIT_FALSE(byte, 2); \
                    } \
                }\
                if ((need >> 3) & 1) { \
                    if ((prefer >> 3) & 1) { \
                        DIVERSIFY_BIT_TRUE(byte, 3); \
                    } else { \
                        DIVERSIFY_BIT_FALSE(byte, 3); \
                    } \
                }\
                if ((need >> 4) & 1) { \
                    if ((prefer >> 4) & 1) { \
                        DIVERSIFY_BIT_TRUE(byte, 4); \
                    } else { \
                        DIVERSIFY_BIT_FALSE(byte, 4); \
                    } \
                }\
                if ((need >> 5) & 1) { \
                    if ((prefer >> 5) & 1) { \
                        DIVERSIFY_BIT_TRUE(byte, 5); \
                    } else { \
                        DIVERSIFY_BIT_FALSE(byte, 5); \
                    } \
                }\
                if ((need >> 6) & 1) { \
                    if ((prefer >> 6) & 1) { \
                        DIVERSIFY_BIT_TRUE(byte, 6); \
                    } else { \
                        DIVERSIFY_BIT_FALSE(byte, 6); \
                    } \
                }\
                if ((need >> 7) & 1) { \
                    if ((prefer >> 7) & 1) { \
                        DIVERSIFY_BIT_TRUE(byte, 7); \
                    } else { \
                        DIVERSIFY_BIT_FALSE(byte, 7); \
                    } \
                }\
            }

        // This one is not guarded with rand() because computing rand() will be more expensive than not doing it.
        #define DIVERSIFY_BOOL(BOOL) { \
                                            if (BOOL) {} \
                                        }

        #define DIVERSIFY_BOOL_TRUE(BOOL) { \
                                            if ((BOOL) == true) {} \
                                        }

        #define DIVERSIFY_BOOL_FALSE(BOOL) { \
                                            if ((BOOL) == false) {} \
                                        }


        #define FLIP_COIN RAND_BUFFER[(RAND_BUFFER_INDEX = (RAND_BUFFER_INDEX + 1) % RAND_BUFFER_SIZE)] <= DIVERSIFY_RAND_THRESHOLD

        #define DIVERSIFY_FLOAT(F)  { \
                                        if (FLIP_COIN) { \
                                            constexpr uint64_t size = decltype(F)::BufferSizeInBytes; \
                                            const uint64_t buffer = F.getRawBits(); \
                                            const uint8_t* baseAddress = (uint8_t*)&buffer; \
                                            switch (size){ \
                                                case 4: {DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 0) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 1) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 2) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 3)} break; \
                                                case 8: {DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 0) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 1) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 2) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 3) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 4) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 5) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 6) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 7)} break; \
                                            } \
                                        } \
                                    }

        #define DIVERSIFY_FLOAT_PREFER(F, prefer, need)   { \
                                                    if (FLIP_COIN) { \
                                                        constexpr uint64_t size = decltype(F)::BufferSizeInBytes; \
                                                        const uint64_t buffer = F.getRawBits(); \
                                                        const uint8_t* baseAddress = (uint8_t*)&buffer; \
                                                        switch (size){ \
                                                            case 4: {   DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 0, ((prefer) & 0xff), ((need) & 0xff)) \
                                                                        DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 1, (((prefer) >> 8) & 0xff), (((need) >> 8) & 0xff)) \
                                                                        DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 2, (((prefer) >> 16) & 0xff), (((need) >> 16) & 0xff)) \
                                                                        DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 3, (((prefer) >> 24) & 0xff), (((need) >> 24) & 0xff))} break; \
                                                            \
                                                            case 8: {   DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 0, ((prefer) & 0xff), ((need) & 0xff)) \
                                                                        DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 1, (((prefer) >> 8) & 0xff), (((need) >> 8) & 0xff)) \
                                                                        DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 2, (((prefer) >> 16) & 0xff), (((need) >> 16) & 0xff)) \
                                                                        DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 3, (((prefer) >> 24) & 0xff), (((need) >> 24) & 0xff)) \
                                                                        DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 4, (((prefer) >> 32) & 0xff), (((need) >> 32) & 0xff)) \
                                                                        DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 5, (((prefer) >> 40) & 0xff), (((need) >> 40) & 0xff)) \
                                                                        DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 6, (((prefer) >> 48) & 0xff), (((need) >> 48) & 0xff)) \
                                                                        DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 7, (((prefer) >> 56) & 0xff), (((need) >> 56) & 0xff))} break; \
                                                        } \
                                                    } \
        }
        
        #define DIVERSIFY_BV_PREFER(BV, prefer, need) { \
        if (FLIP_COIN) { \
            const BufferRef<uint8_t> buffer = BV.getBuffer(); \
            const uint8_t* baseAddress = buffer.get(); \
            constexpr uint64_t size = decltype(BV)::BufferSizeInBytes; \
            switch (size){ \
                case 1: {   DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 0, prefer, need)} break; \
                \
                case 2: {   DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 0, ((prefer) & 0xff), ((need) & 0xff)) \
                            DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 1, (((prefer) >> 8) & 0xff), (((need) >> 8) & 0xff)) } break; \
                \
                case 4: {   DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 0, ((prefer) & 0xff), ((need) & 0xff)) \
                            DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 1, (((prefer) >> 8) & 0xff), (((need) >> 8) & 0xff)) \
                            DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 2, (((prefer) >> 16) & 0xff), (((need) >> 16) & 0xff)) \
                            DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 3, (((prefer) >> 24) & 0xff), (((need) >> 24) & 0xff))} break; \
                \
                case 8: {   DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 0, ((prefer) & 0xff), ((need) & 0xff)) \
                            DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 1, (((prefer) >> 8) & 0xff), (((need) >> 8) & 0xff)) \
                            DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 2, (((prefer) >> 16) & 0xff), (((need) >> 16) & 0xff)) \
                            DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 3, (((prefer) >> 24) & 0xff), (((need) >> 24) & 0xff)) \
                            DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 4, (((prefer) >> 32) & 0xff), (((need) >> 32) & 0xff)) \
                            DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 5, (((prefer) >> 40) & 0xff), (((need) >> 40) & 0xff)) \
                            DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 6, (((prefer) >> 48) & 0xff), (((need) >> 48) & 0xff)) \
                            DIVERSIFY_BV_BYTE_UNCHECKED_PREFER(baseAddress, 7, (((prefer) >> 56) & 0xff), (((need) >> 56) & 0xff))} break; \
            } \
        } \
        }

        #define DIVERSIFY_BV_POS_PREFER(BV, pos, prefer, need) { \
            const BufferRef<uint8_t> buffer = BV.getBuffer(); \
            const uint8_t* baseAddress = buffer.get(); \
            constexpr uint64_t size = decltype(BV)::BufferSizeInBytes; \
            DIVERSIFY_BV_BYTE_PREFER(baseAddress, size, pos, need) \
        }

        #define DIVERSIFY_BV(BV) { \
            if (FLIP_COIN) {\
                const BufferRef<uint8_t> buffer = BV.getBuffer(); \
                const uint8_t* baseAddress = buffer.get(); \
                constexpr uint64_t size = decltype(BV)::BufferSizeInBytes; \
                switch (size){ \
                    case 1: {DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 0)} break; \
                    case 2: {DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 0) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 1)} break; \
                    case 4: {DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 0) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 1) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 2) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 3)} break;\
                    case 8: {DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 0) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 1) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 2) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 3) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 4) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 5) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 6) DIVERSIFY_BV_BYTE_UNCHECKED(baseAddress, 7)} break;\
                    default: \
                        { \
                            DIVERSIFY_BV_BYTE(baseAddress, size, 0) \
                            DIVERSIFY_BV_BYTE(baseAddress, size, 1) \
                            DIVERSIFY_BV_BYTE(baseAddress, size, 2) \
                            DIVERSIFY_BV_BYTE(baseAddress, size, 3) \
                            DIVERSIFY_BV_BYTE(baseAddress, size, 4) \
                            DIVERSIFY_BV_BYTE(baseAddress, size, 5) \
                            DIVERSIFY_BV_BYTE(baseAddress, size, 6) \
                            DIVERSIFY_BV_BYTE(baseAddress, size, 7) \
                            if (size > 8) {                         \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 8) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 9) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 10) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 11) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 12) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 13) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 14) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 15) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 16) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 17) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 18) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 19) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 20) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 21) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 22) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 23) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 24) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 25) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 26) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 27) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 28) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 29) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 30) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 31) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 32) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 33) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 34) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 35) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 36) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 37) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 38) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 39) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 40) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 41) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 42) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 43) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 44) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 45) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 46) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 47) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 48) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 49) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 50) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 51) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 52) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 53) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 54) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 55) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 56) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 57) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 58) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 59) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 60) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 61) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 62) \
                                DIVERSIFY_BV_BYTE(baseAddress, size, 63) \
                            } \
                        } \
                        break; \
                } \
            } \
        }
    #else
        #define DIVERSIFY_BIT(BITSET, BIT_POS)  { \
                                                    bool volatile cond = BITSET.test(BIT_POS) == 1; \
                                                    if (cond){ \
                                                        __asm__("nop\n\t"); \
                                                    } \
                                                } 

        #define DIVERSIFY_FLOAT(F)  { \
                                        std::bitset<64> bits{F.getRawBits()}; \
                                        DIVERSIFY_BIT(bits, 0) \
                                        DIVERSIFY_BIT(bits, 1) \
                                        DIVERSIFY_BIT(bits, 2) \
                                        DIVERSIFY_BIT(bits, 3) \
                                        DIVERSIFY_BIT(bits, 4) \
                                        DIVERSIFY_BIT(bits, 5) \
                                        DIVERSIFY_BIT(bits, 6) \
                                        DIVERSIFY_BIT(bits, 7) \
                                        DIVERSIFY_BIT(bits, 8) \
                                        DIVERSIFY_BIT(bits, 9) \
                                        DIVERSIFY_BIT(bits, 10) \
                                        DIVERSIFY_BIT(bits, 11) \
                                        DIVERSIFY_BIT(bits, 12) \
                                        DIVERSIFY_BIT(bits, 13) \
                                        DIVERSIFY_BIT(bits, 14) \
                                        DIVERSIFY_BIT(bits, 15) \
                                        DIVERSIFY_BIT(bits, 16) \
                                        DIVERSIFY_BIT(bits, 17) \
                                        DIVERSIFY_BIT(bits, 18) \
                                        DIVERSIFY_BIT(bits, 19) \
                                        DIVERSIFY_BIT(bits, 20) \
                                        DIVERSIFY_BIT(bits, 21) \
                                        DIVERSIFY_BIT(bits, 22) \
                                        DIVERSIFY_BIT(bits, 23) \
                                        DIVERSIFY_BIT(bits, 24) \
                                        DIVERSIFY_BIT(bits, 25) \
                                        DIVERSIFY_BIT(bits, 26) \
                                        DIVERSIFY_BIT(bits, 27) \
                                        DIVERSIFY_BIT(bits, 28) \
                                        DIVERSIFY_BIT(bits, 29) \
                                        DIVERSIFY_BIT(bits, 30) \
                                        DIVERSIFY_BIT(bits, 31) \
                                        DIVERSIFY_BIT(bits, 32) \
                                        DIVERSIFY_BIT(bits, 33) \
                                        DIVERSIFY_BIT(bits, 34) \
                                        DIVERSIFY_BIT(bits, 35) \
                                        DIVERSIFY_BIT(bits, 36) \
                                        DIVERSIFY_BIT(bits, 37) \
                                        DIVERSIFY_BIT(bits, 38) \
                                        DIVERSIFY_BIT(bits, 39) \
                                        DIVERSIFY_BIT(bits, 40) \
                                        DIVERSIFY_BIT(bits, 41) \
                                        DIVERSIFY_BIT(bits, 42) \
                                        DIVERSIFY_BIT(bits, 43) \
                                        DIVERSIFY_BIT(bits, 44) \
                                        DIVERSIFY_BIT(bits, 45) \
                                        DIVERSIFY_BIT(bits, 46) \
                                        DIVERSIFY_BIT(bits, 47) \
                                        DIVERSIFY_BIT(bits, 48) \
                                        DIVERSIFY_BIT(bits, 49) \
                                        DIVERSIFY_BIT(bits, 50) \
                                        DIVERSIFY_BIT(bits, 51) \
                                        DIVERSIFY_BIT(bits, 52) \
                                        DIVERSIFY_BIT(bits, 53) \
                                        DIVERSIFY_BIT(bits, 54) \
                                        DIVERSIFY_BIT(bits, 55) \
                                        DIVERSIFY_BIT(bits, 56) \
                                        DIVERSIFY_BIT(bits, 57) \
                                        DIVERSIFY_BIT(bits, 58) \
                                        DIVERSIFY_BIT(bits, 59) \
                                        DIVERSIFY_BIT(bits, 60) \
                                        DIVERSIFY_BIT(bits, 61) \
                                        DIVERSIFY_BIT(bits, 62) \
                                        DIVERSIFY_BIT(bits, 63) \
                                    }

        #define DIVERSIFY_BV_BYTE(BASE_ADDRESS, SIZE, BYTE_POS)     { \
                if (BYTE_POS < SIZE) { \
                    std::bitset<8> bitset{BASE_ADDRESS[BYTE_POS]}; \
                    DIVERSIFY_BIT(bitset, 0); \
                    DIVERSIFY_BIT(bitset, 1); \
                    DIVERSIFY_BIT(bitset, 2); \
                    DIVERSIFY_BIT(bitset, 3); \
                    DIVERSIFY_BIT(bitset, 4); \
                    DIVERSIFY_BIT(bitset, 5); \
                    DIVERSIFY_BIT(bitset, 6); \
                    DIVERSIFY_BIT(bitset, 7); \
                } \
            }

        #define DIVERSIFY_BOOL(BOOL) { \
                                            bool volatile cond = BOOL == true; \
                                            if (cond){ \
                                                __asm__("nop\n\t"); \
                                            } \
                                        } 


        #define DIVERSIFY_BV(BV) { \
            const BufferRef<uint8_t> buffer = BV.getBuffer(); \
            const uint8_t* baseAddress = buffer.get(); \
            constexpr uint64_t size = decltype(BV)::size; \
            DIVERSIFY_BV_BYTE(baseAddress, size, 0) \
            DIVERSIFY_BV_BYTE(baseAddress, size, 1) \
            DIVERSIFY_BV_BYTE(baseAddress, size, 2) \
            DIVERSIFY_BV_BYTE(baseAddress, size, 3) \
            DIVERSIFY_BV_BYTE(baseAddress, size, 4) \
            DIVERSIFY_BV_BYTE(baseAddress, size, 5) \
            DIVERSIFY_BV_BYTE(baseAddress, size, 6) \
            DIVERSIFY_BV_BYTE(baseAddress, size, 7) \
            if (size > 8) {                         \
                DIVERSIFY_BV_BYTE(baseAddress, size, 8) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 9) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 10) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 11) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 12) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 13) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 14) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 15) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 16) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 17) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 18) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 19) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 20) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 21) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 22) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 23) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 24) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 25) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 26) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 27) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 28) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 29) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 30) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 31) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 32) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 33) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 34) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 35) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 36) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 37) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 38) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 39) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 40) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 41) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 42) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 43) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 44) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 45) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 46) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 47) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 48) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 49) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 50) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 51) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 52) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 53) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 54) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 55) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 56) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 57) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 58) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 59) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 60) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 61) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 62) \
                DIVERSIFY_BV_BYTE(baseAddress, size, 63) \
            } \
        }
    #endif
#endif