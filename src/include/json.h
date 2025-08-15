
#ifndef JSON_PARSE_H_HEHAHHEHEHEHHEHE
#define JSON_PARSE_H_HEHAHHEHEHEHHEHE

enum JsonType {
    // this is so that we can differentiate between full and empty entries
    JsonEmpty,
    JsonObject,
    JsonArray,
    JsonString,
    JsonNumber,
    JsonTrue,
    JsonFalse,
    JsonNull,
    JsonKey
};

struct JsonAST {
    // type of the json object
    // this should be an int in modern c
    enum JsonType type;
    // this represents the offset in the SOURCE STRING.
    int off;
    // If this is an OBJECT or an ARRAY,
    // this represents the total amount of entries (or k/v pairs)
    // present in our data structure.
    // If this is SOMETHING ELSE, this represents the amount of
    // chars the value takes in the SOURCE STRING.
    int len;
    // If this is an OBJECT or an ARRAY,
    // this is the number you have to add to get to the next sibling
    // entry in the data structure.
    // If this is a KEY, this value is number you need to add to
    // the array index to get the next key (or parse entry).
    // If this is SOMETHING ELSE, this value is 1.
    int size;
};

enum JsonStatus {
    JsonSuccess = 0,
    JsonErrStart,
    JsonErrExpectedComma,
    JsonErrInvalidKey,
    JsonErrExpectedColon,
    JsonErrUntermArr,
    JsonErrUntermObj,
    JsonErrTrue,
    JsonErrFalse,
    JsonErrNull,
    JsonErrNum,
    JsonErrASTFull,
    JsonErrUntermString,
};

static const char* const JsonStatusStrings[] = {
    "Success",
    "Json files should start with an object or array.",
    "Expected a ',', maybe you forgot a '}' or a ']'?",
    "Expected a string for an object key.",
    "Expected a ':', maybe you forgot a '}' or a ']'?",
    "Expected a valid value or a ']'",
    "Expected a valid key or a '}'",
    "Found a 't', expected 'true'",
    "Found a 'f', expected 'false'",
    "Found a 'n', expected 'null'",
    "AST buffer is full",
    "Expected a '\"' and/or found a control character in a string.",
};

struct JsonParseInfo {
    // status code. On error, this will be nonzero. You can
    // do JsonStatusStrings[ status ] to get a string 
    // corresponding to the parse error.
    enum JsonStatus status;
    // line of the error, or on success, this is the number
    // of lines in the file
    int line;
    // col of the error, or on success, this is the column
    // of the last character
    int col;
    // file offset of the error.
    int off;
    // this dictates how many characters correspond to a tab.
    // This is an argument and not set by the parser.
    int tab_chars;
};

int parseBlob ( struct JsonAST* res, int res_size, 
                struct JsonParseInfo* pinfo, char* str, int size,
                int* res_cnt );

void printASTLst ( struct JsonAST* res, int count );
void printParseInfo ( struct JsonParseInfo* d );

#endif
