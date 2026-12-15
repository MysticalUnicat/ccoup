// ccoup
#pragma once
/* Which types of declaration a use of a name can mean, likeliest first. */
struct name_type {
    const char *use; /* as passed to a free_name_fn */
    const char *types[4];
};
