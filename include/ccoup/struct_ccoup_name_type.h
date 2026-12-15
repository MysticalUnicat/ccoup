// ccoup
#pragma once
/* Which types of declaration a use of a name can mean, likeliest first. */
struct ccoup_name_type {
    const char *use; /* as passed to a ccoup_free_name_fn */
    const char *types[4];
};
