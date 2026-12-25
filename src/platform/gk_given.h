/* gk_given.h -- Inside GameKit: what a game must give, as the header of the call says.
 * A PC build of type Debug stops where it does not; others trust it. What comes from a
 * network or a file is always checked. */
#ifdef GK_DEBUG
#include <assert.h>
#define GK_GIVEN(what) assert(what)
#else
#define GK_GIVEN(what) ((void)0)
#endif
