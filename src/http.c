
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <assert.h>

const char httpget[4] = "GET ";
const char httpver[11] = " HTTP/1.1\r\n";
const char newln[2] = "\r\n";
const char newln2[4] = "\r\n\r\n";
const size_t httpgetsize = sizeof( httpget );
const size_t httpversize = sizeof( httpver );
const size_t newlnsize = sizeof( newln );
const size_t newln2size = sizeof( newln2 );

ssize_t basicHttpReqString ( const char* const path, const size_t pathlen,
    char* result, const size_t resultsize ) {
  assert( path );
  assert( result );
  if ( resultsize < pathlen + httpgetsize + 
        httpversize + newlnsize )
    return -1;

  size_t copied = 0;
  memcpy( result         , httpget, httpgetsize );
  copied += httpgetsize;
  memcpy( result + copied, path, pathlen );
  copied += pathlen;
  memcpy( result + copied, httpver, httpversize );
  copied += httpversize;
  memcpy( result + copied, newln, newlnsize );
  copied += newlnsize;

  return copied;
}


