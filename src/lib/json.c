
/*
 * This is the JsonAST returned by the parsers
 * 
 * By default, numbers aren't parsed, however, if you want to
 * parse a number, we provide a number of parsing functions
 *
 * We also provide a string "expanding" function.
 *
 * The idea is that these structures are in a list
 *  - strings, numbers, true, false, and null are a single block
 *  - keys, counted as different than strings, expect a value
 *      directly after them in the list.
 *  - objects have a list of key-value pairs after them. The amount
 *      of these pairs is in len. The next entry is located at
 *      (obj ind) + size.
 *  - arrays have a list of values after them. len and size have the 
 *      same semantical values.
 *  - Obviously, arrays and objects can be composed in one another.
 *      This is the reason for the off / size duo.
 *
 * NAVIGATION:
 *  - To do a full traverse, just loop through the array.
 *  - To navigate horizontally and not by depth, increment the 
 *
 * You may notice there are no char* s. The values in this AST
 * directly reference offsets in the source string.
 */

#include <stdio.h>
#include <string.h>
#include "json.h"

// This is strictly for debugging
#include "logging.h"
#include <assert.h>

int whitesp ( struct JsonParseInfo* pinfo, char* str, int size ) {
    int off = 0;
    char c = *str;
    while ( off < size && ( c == ' '  || c == '\r' || 
                            c == '\n' || c == '\t' ) ) {
        if ( c == '\n' ) {
            pinfo->line += 1;
            pinfo->col = 1;
        } else if ( c == '\t' ) {
            pinfo->col += pinfo->tab_chars;
        } else {
            pinfo->col += 1;
        }
        off += 1;
        c = str[ off ];
    }
    pinfo->off += off;
    return off;
}

int parseVal ( struct JsonAST* res, int res_size, int* res_cnt, 
               struct JsonParseInfo* pinfo, char* str, int size );
int parseObj ( struct JsonAST* res, int res_size, int* res_cnt,
               struct JsonParseInfo* pinfo, char* str, int size );
int parseArr ( struct JsonAST* res, int res_size, int* res_cnt, 
               struct JsonParseInfo* pinfo, char* str, int size );
int parseStr ( struct JsonAST* res, int res_size, int* res_cnt, 
               struct JsonParseInfo* pinfo, char* str, int size );
int parseNum ( struct JsonAST* res, int res_size, int* res_cnt, 
               struct JsonParseInfo* pinfo, char* str, int size );

void printASTLst ( struct JsonAST* res, int count ) {
  printf( "\tres (count == %i):\n", count );
  for ( int i = 0; i < count; i++ ) {
    printf( "\t\t{ type: %i, off: %i, len: %i, size: %i }\n",
      res[ i ].type, res[ i ].off, res[ i ].len, res[ i ].size );
  }
}
void printParseInfo ( struct JsonParseInfo* d ) {
  printf( "\tpinfo: { status: %i, line: %i, col: %i, off: %i, tab: %i }\n",
      d->status, d->line, d->col, d->off, d->tab_chars );
}


int parseStr ( struct JsonAST* res, int res_size, int* res_cnt, 
               struct JsonParseInfo* pinfo, char* str, int size ) {
    int off = 0;

    assert( res != 0 );
    assert( res_size > 0 );
    assert( res_cnt != 0 );
    assert( pinfo != 0 );
    assert( str != 0 );
    assert( size > 0 );

    log_debug( "in parseStr\n\tsrc: '%.16s' | off: %i | size: %i", str, pinfo->off, size );
  
    // for our purposes, a \ will escape any (non control) character 
    // after it. This isn't technically 100% valid json, but it works
    // for the common case, and if you want 100% validity, you can 
    // expand the string afterwards.
    while ( off < size && 
            str[ off ] != '"' &&
            str[ off ] >= 0x20 ) {
        off += 1 + ( str[ off ] == '\\' &&
                     off + 1 < size &&
                     str[ off + 1 ] >= 0x20 );
    }
   
    // check for "
    if ( off >= size || str[ off ] != '"' ) {
        if ( off < size && str[ off ] != '"' )
            pinfo->status = JsonErrUntermString;
        pinfo->col += off;
        pinfo->off += off;
        return -1;
    }

    // we already check for res_size
    res->type = JsonString;
    res->off = pinfo->off;
    res->size = 1;
    res->len = off;
    *res_cnt += 1;

    off += 1;
    pinfo->col += off;
    pinfo->off += off;

    log_debug( "exiting parseStr\n\tsrc: '%.16s' | off: %i | size: %i", str+off, pinfo->off, size );
    printASTLst( res, 1 );
    printParseInfo( pinfo );

    return off;
}

int parseNum ( struct JsonAST* res, int res_size, int* res_cnt, 
               struct JsonParseInfo* pinfo, char* str, int size ) {
    int off = 0;

    assert( res != 0 );
    assert( res_size > 0 );
    assert( res_cnt != 0 );
    assert( pinfo != 0 );
    assert( str != 0 );
    assert( size > 0 );

    log_debug( "in parseNum\n\tsrc: '%.16s' | off: %i | size: %i", str, pinfo->off, size );
   
    // This function does not validate numbers, it just
    // absorbs number characters. Of course, this can lead
    // to false positives, but you will find out as soon as
    // you try to parse the number.
    while ( off < size && ( 
                ( '0' <= str[ off ] && '9' >= str[ off ] ) ||
                ( '+' == str[ off ] ) || 
                ( '-' == str[ off ] ) || 
                ( 'e' == str[ off ] ) ||
                ( 'E' == str[ off ] ) ||
                ( '.' == str[ off ] ) ) ) {
        off += 1;
    }
    // do this BEFORE we increment off!
    res->off = pinfo->off;
    
    pinfo->off += off;
    pinfo->col += off;

    if ( off == 0 || off >= size ) {
        pinfo->status = JsonErrNum;
        return -1;
    }
    
    // we already check for res_size
    res->type = JsonNumber;
    res->size = 1;
    res->len = off;
    *res_cnt += 1;
    
    log_debug( "exiting parseNum\n\tsrc: '%.16s' | off: %i | size: %i", str+off, pinfo->off, size );
    printASTLst( res, 1 );
    printParseInfo( pinfo );
    
    return off;
}

int parseVal ( struct JsonAST* res, int res_size, int* res_cnt, 
               struct JsonParseInfo* pinfo, char* str, int size ) {

    assert( res != 0 );
    assert( res_size > 0 );
    assert( res_cnt != 0 );
    assert( pinfo != 0 );
    assert( str != 0 );
    assert( size > 0 );

    log_debug( "in parseVal\n\tsrc: '%.16s' | off: %i | size: %i", str, pinfo->off, size );
    
    if ( res_size <= 0 ) {
        pinfo->status = JsonErrASTFull;
        return -1;
    }
    if ( size <= 0 ) {
        return -1;
    }
    pinfo->col += 1;
    pinfo->off += 1;
    int k = 0;

    switch ( *str ) {
        case '"':
            k = parseStr( res, res_size, res_cnt, 
                             pinfo, str + 1, size - 1 );
            return k + (k >= 0);
            break;
        case 't':
            if ( strncmp( str + 1, "rue", 
                           size < 3 ? size : 3 ) ) {
                pinfo->status = JsonErrTrue;
                return -1; 
            } else {
                res->type = JsonTrue;
                res->len = 4;
                res->off = pinfo->off - 1;
                res->size = 1;
                *res_cnt += 1;
                return 4;
            }
            break;
        case 'f':
            if ( strncmp( str + 1, "alse", 
                           size < 4 ? size : 4 ) ) {
                pinfo->status = JsonErrFalse;
                return -1; 
            } else {
                res->type = JsonFalse;
                res->len = 5;
                res->off = pinfo->off - 1;
                res->size = 1;
                *res_cnt += 1;
                return 5;
            }
            break;
        case 'n':
            if ( strncmp( str + 1, "ull", 
                           size < 3 ? size : 3 ) ) {
                pinfo->status = JsonErrNull;
                return -1; 
            } else {
                res->type = JsonNull;
                res->len = 4;
                res->off = pinfo->off - 1;
                res->size = 1;
                *res_cnt += 1;
                return 4;
            }
            break;
        case '[':
            k = parseArr( res, res_size, res_cnt, 
                             pinfo, str + 1, size - 1 );
            return k + (k >= 0);
            break;
        case '{':
            k = parseObj( res, res_size, res_cnt, 
                             pinfo, str + 1, size - 1 );
            return k + (k >= 0);
            break;
        default:
            pinfo->col -= 1;
            pinfo->off -= 1;
            return parseNum( res, res_size, res_cnt, 
                             pinfo, str, size );
            break;
    }
}

// We assume we've parsed and found the {
int parseObj ( struct JsonAST* res, int res_size, int* res_cnt, 
               struct JsonParseInfo* pinfo, char* str, int size ) {
    int off = 0;
    int err = 0;
    int loops = 0;
    int resoff = 1;

    assert( res != 0 );
    assert( res_size > 0 );
    assert( res_cnt != 0 );
    assert( pinfo != 0 );
    assert( str != 0 );
    assert( size > 0 );

    log_debug( "in parseObj\n\tsrc: '%.16s' | off: %i | size: %i", str, pinfo->off, size );
    
    // we already check for size
    res->type = JsonObject;
    // we can assume, safely, that since the { was parsed, the off
    // in the string is actually the previous character
    res->off = pinfo->off - 1;
    
    // first ent won't have a comma before it
    off -= 1;
    pinfo->off -= 1;
    do {
        // skip the comma. First ent won't have a commd, and for
        // subsequent entries, we verified we have a comma already.
        off += 1;
        pinfo->off += 1;

        // record resoff for key size 
        int key_off = resoff;
   
        // parse whitespace
        off += whitesp( pinfo, str + off, size - off );

        // parseStr expects " to be parsed
        if ( off < size && str[ off ] != '"' ) {
            pinfo->status = JsonErrInvalidKey;
            return -1;
        }
        off += 1;
        pinfo->off += 1;
        // parse object key & handle error
        err = parseStr( res + resoff, res_size - resoff, 
               &resoff, pinfo, str + off, 
                  size - off );
        if ( err == -1 ) {
            // defer to more specific errors
            if ( ! pinfo->status )
                pinfo->status = JsonErrInvalidKey;
            return -1;
        }
        // fix the type to key
        res[ key_off ].type = JsonKey;
        off += err;
        off += whitesp( pinfo, str + off, size - off );

        // absorb and expect colon
        if ( off < size && str[ off ] != ':' ) {
            if ( ! pinfo->status )
                pinfo->status = JsonErrExpectedColon;
            return -1;
        }
        off += 1;
        pinfo->off += 1;
        off += whitesp( pinfo, str + off, size - off );

        // parse object value & handle error
        err = parseVal( res + resoff, res_size - resoff, 
               &resoff, pinfo, str + off, 
                  size - off );
        if ( err == -1 ) {
            if ( ! pinfo->status )
                pinfo->status = JsonErrUntermObj;
            return -1;
        }
        off += err;
        off += whitesp( pinfo, str + off, size - off );

        // we have to update the key size
        res[ key_off ].size = resoff - key_off;
        loops += 1;
    } while ( off < size && str[ off ] == ',' ); 

    // if no comma, we should recieve a brace and be done. 
    if ( off < size && str[ off ] == '}' ) {
        // k/v pairs are loops that we made
        res->len = loops;
        // total elms added is in resoff
        res->size = resoff;
        // we add our total to res_cnt
        *res_cnt += resoff;
        off += 1;
        pinfo->col += off;
        pinfo->off += off;
        log_debug( "exiting parseObj\n\tsrc: '%.16s' | off: %i | size: %i", str+off, pinfo->off, size );
        printASTLst( res, resoff );
        printParseInfo( pinfo );
        return off;
    }

    pinfo->col += off;
    pinfo->off += off;

    // This means we ran out of characters
    if ( ! pinfo->status )
        pinfo->status = JsonErrUntermObj;
    return -1;
}

// We assume we've parsed and found the [
int parseArr ( struct JsonAST* res, int res_size, int* res_cnt, 
               struct JsonParseInfo* pinfo, char* str, int size ) {
    int off = 0;
    int err = 0;
    int loops = 0;
    int resoff = 1;

    assert( res != 0 );
    assert( res_size > 0 );
    assert( res_cnt != 0 );
    assert( pinfo != 0 );
    assert( str != 0 );
    assert( size > 0 );

    log_debug( "in parseArr\n\tsrc: '%.16s' | off: %i | size: %i", str, pinfo->off, size );

    // we already check for size
    res->type = JsonArray;
    // we can assume, safely, that since the [ was parsed, the off
    // in the string is actually the previous character
    res->off = pinfo->off - 1;
    
    // first ent won't have a comma before it, so this cancels out the
    // additions in the loop.
    off -= 1;
    pinfo->off -= 1;
    do {
        // skip the comma. First ent won't have a commd, and for
        // subsequent entries, we verified we have a comma already.
        off += 1;
        pinfo->off += 1;

        // parse whitespace
        off += whitesp( pinfo, str + off, size - off );

        // parse array value & handle error
        err = parseVal( res + resoff, res_size - resoff, 
               &resoff, pinfo, str + off, 
                  size - off );
        if ( err == -1 ) {
            // defer to more specific errors
            if ( ! pinfo->status )
                pinfo->status = JsonErrUntermArr;
            return -1;
        }
        // skip value
        off += err;
        // skip more whitespace
        off += whitesp( pinfo, str + off, size - off );

        loops += 1;
    } while ( off < size && str[ off ] == ',' );

    // If we didn't have a comma, we most certainly should have a brace.
    if ( off < size && str[ off ] == ']' ) {
        // array elms are loops that we made
        res->len = loops;
        // total elms added is in resoff
        res->size = resoff;
        // we add our total to res_cnt
        *res_cnt += resoff;
        off += 1;
        pinfo->col += off;
        pinfo->off += off;
    
        log_debug( "exiting parseArr\n\tsrc: '%.16s' | off: %i | size: %i", str+off, pinfo->off, size );
        printASTLst( res, resoff );
        printParseInfo( pinfo );
        return off;
    }
    pinfo->col += off;
    pinfo->off += off;

    // We did, indeed, not have a brace.
    if ( ! pinfo->status )
        pinfo->status = JsonErrUntermArr;
    return -1;
}

int parseBlob ( struct JsonAST* res, int res_size, 
                struct JsonParseInfo* pinfo, char* str, int size,
                int* res_cnt ) {
    assert( res != 0 );
    assert( res_size > 0 );
    assert( res_cnt != 0 );
    assert( pinfo != 0 );
    assert( str != 0 );
    assert( size > 0 );

    puts("");
    log_debug( "STARTING CALL\n\tsrc: '%.16s' | off: %i | size: %i", str, pinfo->off, size );
    
    pinfo->line = 1;
    pinfo->col = 0;
    pinfo->off = 0;

    // skip whitespace
    int off = whitesp( pinfo, str, size );
    
    pinfo->col += 1;
    pinfo->off += 1;
    pinfo->status = 0;

    if ( pinfo->tab_chars <= 0 )
        pinfo->tab_chars = 1;
    
    int k = 0;

    switch ( str[ off ] ) {
        case '{':
            k = parseObj( res, res_size, res_cnt, pinfo, 
                             str + pinfo->off, size - pinfo->off );
            return k + (k >= 0) + off;
            break;
        case '[':
            k = parseArr( res, res_size, res_cnt, pinfo, 
                             str + pinfo->off, size - pinfo->off );
            return k + (k >= 0) + off;
            break;
        default:
            pinfo->status = JsonErrStart; 
            return -1;
            break;
    }
}
