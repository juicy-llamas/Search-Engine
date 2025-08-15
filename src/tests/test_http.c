
// test boilerplate

#include "root.h"
#include "memory.h"
#include "assert_macros.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>

#include "http.h"

int test ();

#ifndef BENCH_TESTING
int main () {
    return test();
}
#endif

int test () {
    // begin the test
    
    #define path1 ""
    #define path2 "/stuff"
    #define path3 "/"
    #define path4 "/i/am/a/long/path/this/is/a/very/long/path/sdflkjlsdkfjsldkfjsdlkfj?wier=382&stuff=%5c&key=value"
    char result[ 4096 ] = {0};

    assert_eq( basicHttpReqString( path1, 0, result, 0 ), -1 );
    assert_steq( result, "" );
    assert_eq( basicHttpReqString( path1, 0, result, 16 ), -1 );
    assert_steq( result, "" );
    assert_eq( basicHttpReqString( path1, 0, result, 17 ), 17 );
    assert_steq( result, "GET  HTTP/1.1\r\n\r\n" );
    memset( result, 0, 4096 );

    assert_eq( basicHttpReqString( path2, sizeof( path2 ) - 1, 
          result, 16 + sizeof( path2 ) - 1 ), -1 );
    assert_steq( result, "" );
    assert_eq( basicHttpReqString( path2, sizeof( path2 ) - 1, 
          result, 17 + sizeof( path2 ) - 1 ), (ssize_t)( 17 + 
          sizeof( path2 ) - 1 ) );
    assert_steq( result, "GET " path2 " HTTP/1.1\r\n\r\n" );
    memset( result, 0, 4096 );

    assert_eq( basicHttpReqString( path3, sizeof( path3 ) - 1, 
          result, 16 + sizeof( path3 ) - 1 ), -1 );
    assert_steq( result, "" );
    assert_eq( basicHttpReqString( path3, sizeof( path3 ) - 1, 
          result, 17 + sizeof( path3 ) - 1 ), (ssize_t)( 17 + 
          sizeof( path3 ) - 1 ) );
    assert_steq( result, "GET " path3 " HTTP/1.1\r\n\r\n" );
    memset( result, 0, 4096 );

    assert_eq( basicHttpReqString( path4, sizeof( path4 ) - 1, 
          result, 16 + sizeof( path4 ) - 1 ), -1 );
    assert_steq( result, "" );
    assert_eq( basicHttpReqString( path4, sizeof( path4 ) - 1,
          result, 17 + sizeof( path4 ) - 1 ), (ssize_t)( 17 + 
          sizeof( path4 ) - 1 ) );
    assert_steq( result, "GET " path4 " HTTP/1.1\r\n\r\n" );
    memset( result, 0, 4096 );

    // end the test
    return 0;
}
