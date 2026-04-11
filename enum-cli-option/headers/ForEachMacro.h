#include <boost/preprocessor.hpp>

#define ID_OP(_, f, elem) f(elem)

#define FOR_EACH(macro, ...) \
    BOOST_PP_SEQ_FOR_EACH(ID_OP, macro, BOOST_PP_VARIADIC_TO_SEQ(__VA_ARGS__))
