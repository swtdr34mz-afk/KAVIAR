/* the decoder of the sea's film: PL_MPEG by Dominic Szablewski, MIT license (pl_mpeg.h) */
#if defined(_MSC_VER)
 #pragma warning(push, 0)
 #pragma warning(disable: 4244 4267 4456 4457 4701 4702 4703)
#elif defined(__GNUC__)
 #pragma GCC diagnostic ignored "-Wall"
 #pragma GCC diagnostic ignored "-Wextra"
 #pragma GCC diagnostic ignored "-Wconversion"
 #pragma GCC diagnostic ignored "-Wsign-conversion"
 #pragma GCC diagnostic ignored "-Wold-style-cast"
 #pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#define PLM_NO_STDIO
#define PL_MPEG_IMPLEMENTATION
#include "pl_mpeg.h"
