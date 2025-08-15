
// test boilerplate

#include "root.h"
#include "memory.h"
#include "logging.h"
#include "assert_macros.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>

#include "json.h"

int test ();

#ifndef BENCH_TESTING
int main () {
    return test();
}
#endif

int test () {
    log_stream( 0, 1 );

    // begin the test

    struct JsonAST res[ 512 ] = {0};
    const int res_size = 512;
    struct JsonParseInfo pinfo;
    int res_cnt = 0;
    int err = 0;

    char invalid1[] = "This is not valid json";
    char invalid2[] = "[ \"I have an unterminated brace\" ";
    char invalid3[] = "{ \"I also\": \"have an unterminated brace\" ";
    char invalid4[] = "{ \"I don't have a colon\" }";
    char invalid5[] = "{ \"I am\": {\"a\":\"nested object\"} ";
    char invalid6[] = "{ true: \"This shouldn't work\" }";

    char test1[] = "[ \"This is valid json\" ]";
    char test2[] = "{ \"This is\": \"also valid json\" }";
    char test3[] = "  \n {\t\"This is\": \r\n\"also valid json\"  }  ";
    char test4[] = "[ \"This is\", \n\"valid json\", \r\n\t-1.38e3 ]";
    char test5[] = "{}";
    char test6[] = "[]";
    char test7[] = "{ \"This is\": { \"a\": [ \"set\",\n \"of nested\", \"objects\" ], \"b\": 123, \"c\": [] }";

    struct JsonAST test1res[] = {
        { .type=JsonArray, .off=0, .len=1, .size=2 },
        { .type=JsonString, .off=3, .len=18, .size=1 },
        { .type=JsonEmpty, .off=0, .len=0, .size=0 },
    };
    struct JsonAST test2res[] = {
        { .type=JsonObject, .off=0, .len=1, .size=3 },
        { .type=JsonKey, .off=3, .len=7, .size=2 },
        { .type=JsonString, .off=14, .len=15, .size=1 },
        { .type=JsonEmpty, .off=0, .len=0, .size=0 },
    };
    struct JsonAST test3res[] = {
        { .type=JsonObject, .off=4, .len=1, .size=3 },
        { .type=JsonKey, .off=7, .len=7, .size=2 },
        { .type=JsonString, .off=20, .len=15, .size=1 },
        { .type=JsonEmpty, .off=0, .len=0, .size=0 },
    };
    struct JsonAST test4res[] = {
        { .type=JsonArray, .off=0, .len=3, .size=4 },
        { .type=JsonString, .off=3, .len=7, .size=1 },
        { .type=JsonString, .off=15, .len=10, .size=1 },
        { .type=JsonNumber, .off=31, .len=7, .size=1 },
        { .type=JsonEmpty, .off=0, .len=0, .size=0 },
    };
    struct JsonAST test5res[] = {
        { .type=JsonArray, .off=0, .len=0, .size=1 },
        { .type=JsonEmpty, .off=0, .len=0, .size=0 },
    };
    struct JsonAST test6res[] = {
        { .type=JsonObject, .off=0, .len=0, .size=1 },
        { .type=JsonEmpty, .off=0, .len=0, .size=0 },
    };
    struct JsonAST test7res[] = {
        { .type=JsonObject, .off=0, .len=3, .size=1 },
    };

    assert_eq( parseBlob( res, res_size, &pinfo, 
                invalid1, sizeof( invalid1 ), &res_cnt ), -1 );
    assert_eq( pinfo.status, (enum JsonStatus)JsonErrStart );

    assert_eq( parseBlob( res, res_size, &pinfo, 
                invalid2, sizeof( invalid2 ), &res_cnt ), -1 );
    assert_eq( pinfo.status, (enum JsonStatus)JsonErrUntermArr );

    assert_eq( parseBlob( res, res_size, &pinfo, 
                invalid3, sizeof( invalid3 ), &res_cnt ), -1 );
    assert_eq( pinfo.status, (enum JsonStatus)JsonErrUntermObj );
    
    memset( res, 0, sizeof( struct JsonAST ) * 512 );
    res_cnt = 0;
    
    err =  parseBlob( res, res_size, &pinfo,
        test1, sizeof( test1 ), &res_cnt ),
    assert_eq( pinfo.status, (enum JsonStatus)JsonSuccess );
    assert_eq( err, (int)sizeof( test1 )-1 );
    assert_eq( res_cnt, 2 );
    for ( unsigned int i = 0; i < 
        sizeof( test1res ) / sizeof( struct JsonAST );
      i++ ) {
        printf( "On index %i\n", i );
        assert_eq( res[ i ].type, test1res[ i ].type  );
        assert_eq( res[ i ].off, test1res[ i ].off  );
        assert_eq( res[ i ].len, test1res[ i ].len  );
        assert_eq( res[ i ].size, test1res[ i ].size  );
    }
    
    memset( res, 0, sizeof( struct JsonAST ) * 512 );
    res_cnt = 0;
    
    err =  parseBlob( res, res_size, &pinfo,
        test2, sizeof( test2 ), &res_cnt ),
    assert_eq( pinfo.status, (enum JsonStatus)JsonSuccess );
    assert_eq( err, (int)sizeof( test2 )-1 );
    assert_eq( res_cnt, 3 );
    for ( unsigned int i = 0; i < 
        sizeof( test2res ) / sizeof( struct JsonAST );
      i++ ) {
        printf( "On index %i\n", i );
        assert_eq( res[ i ].type, test2res[ i ].type  );
        assert_eq( res[ i ].off, test2res[ i ].off  );
        assert_eq( res[ i ].len, test2res[ i ].len  );
        assert_eq( res[ i ].size, test2res[ i ].size  );
    }

    memset( res, 0, sizeof( struct JsonAST ) * 512 );
    res_cnt = 0;
    
    err =  parseBlob( res, res_size, &pinfo,
        test3, sizeof( test3 ), &res_cnt ),
    assert_eq( pinfo.status, (enum JsonStatus)JsonSuccess );
    // doesn't parse the last two spaces
    assert_eq( err, (int)sizeof( test3 )-1 - 2 );
    assert_eq( res_cnt, 3 );
    for ( unsigned int i = 0; i < 
        sizeof( test3res ) / sizeof( struct JsonAST );
      i++ ) {
        printf( "On index %i\n", i );
        assert_eq( res[ i ].type, test3res[ i ].type  );
        assert_eq( res[ i ].off, test3res[ i ].off  );
        assert_eq( res[ i ].len, test3res[ i ].len  );
        assert_eq( res[ i ].size, test3res[ i ].size  );
    }

    memset( res, 0, sizeof( struct JsonAST ) * 512 );
    res_cnt = 0;
    
    err =  parseBlob( res, res_size, &pinfo,
        test4, sizeof( test4 ), &res_cnt ),
    assert_eq( pinfo.status, (enum JsonStatus)JsonSuccess );
    // doesn't parse the last two spaces
    assert_eq( err, (int)sizeof( test4 )-1 );
    assert_eq( res_cnt, 4 );
    for ( unsigned int i = 0; i < 
        sizeof( test4res ) / sizeof( struct JsonAST );
      i++ ) {
        printf( "On index %i\n", i );
        assert_eq( res[ i ].type, test4res[ i ].type  );
        assert_eq( res[ i ].off, test4res[ i ].off  );
        assert_eq( res[ i ].len, test4res[ i ].len  );
        assert_eq( res[ i ].size, test4res[ i ].size  );
    }

    memset( res, 0, sizeof( struct JsonAST ) * 512 );
    res_cnt = 0;
    
    err =  parseBlob( res, res_size, &pinfo,
        test4, sizeof( test4 ), &res_cnt ),
    assert_eq( pinfo.status, (enum JsonStatus)JsonSuccess );
    // doesn't parse the last two spaces
    assert_eq( err, (int)sizeof( test4 )-1 );
    assert_eq( res_cnt, 4 );
    for ( unsigned int i = 0; i < 
        sizeof( test4res ) / sizeof( struct JsonAST );
      i++ ) {
        printf( "On index %i\n", i );
        assert_eq( res[ i ].type, test4res[ i ].type  );
        assert_eq( res[ i ].off, test4res[ i ].off  );
        assert_eq( res[ i ].len, test4res[ i ].len  );
        assert_eq( res[ i ].size, test4res[ i ].size  );
    }

    // end the test
    return 0;
}
