// Included in front of every file by a build with RT4_HARDENED: the library's containers check their indexes,
// as RT4_CHECKED has the client's own ones do. (The compiler's wrapper turns this off on its command line.)
#undef _LIBCPP_HARDENING_MODE
#define _LIBCPP_HARDENING_MODE _LIBCPP_HARDENING_MODE_EXTENSIVE
// A bad one stops the program right there.
#define _LIBCPP_ENABLE_EXPERIMENTAL  // (choosing that is)
#undef _LIBCPP_ASSERTION_SEMANTIC
#define _LIBCPP_ASSERTION_SEMANTIC _LIBCPP_ASSERTION_SEMANTIC_QUICK_ENFORCE
