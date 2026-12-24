# Kakoune support for saving Ccoup views. Add this to your kakrc:
#
#     source /path/to/ccoup/tools/ccoup.kak
#
# Kakoune does not notice when a save is refused on closing the file. This shows
# why it was, and adds a command to merge your changes into the current code.

declare-option -hidden str ccoup_id

define-command -hidden ccoup-read-id %{
    evaluate-commands -draft %{
        execute-keys '%s\A// ccoup view \K[0-9a-f]{8}<ret>'
        set-option buffer ccoup_id %val{selection}
    }
}

define-command -hidden ccoup-check %{
    ccoup-read-id
    evaluate-commands %sh{
        root=${kak_buffile%/query/*}; root=${root%/src/*.c}; root=${root%/src.c}
        reason=$root/query/failed/$kak_opt_ccoup_id/reason
        [ -e "$reason" ] || exit 0
        text=$(sed "s/'/''/g" "$reason" | paste -sd ';')
        # Not an error: Kakoune only logs those when they come from a hook.
        printf "echo -markup '{Error}NOT saved'\ninfo -title 'ccoup: NOT saved' '%s'" "$text"
    }
}

define-command ccoup-merge -docstring 'ccoup-merge: after a refused save, merge
the changes in this buffer into the current code. Check the result, then write it.' %{
    ccoup-read-id
    # Make sure that Ccoup knows about it, even if Kakoune refused to write.
    try %{ write! }
    evaluate-commands %sh{
        root=${kak_buffile%/query/*}; root=${root%/src/*.c}; root=${root%/src.c}
        [ -e "$root/query/failed/$kak_opt_ccoup_id/reason" ] ||
            echo "fail 'ccoup: nothing to merge, this view is saved'"
    }
    execute-keys -draft '%|f=${kak_buffile%%/query/*}; f=${f%%/src/*.c}; f=${f%%/src.c}/query/failed/$kak_opt_ccoup_id; t=$(mktemp -d); cat <gt> "$t/yours"; cat "$f/base.c" <gt> "$t/base"; cat "$f/current.c" <gt> "$t/current"; git merge-file -p -L yours -L base -L current "$t/yours" "$t/base" "$t/current"; rm -r "$t"<ret>'
    echo 'ccoup: merged; look for <<<<<<<, then write'
}

# Not for query/check/<id>.c, which is only checked: an earlier refused save is not about it.
hook -group ccoup global BufWritePost .*/(query/(?!check/)(\w+=\w+/)*(\w+/[^/]+|src)|src/[^/]+|src)\.c %{
    try %{ ccoup-check } # not a view, if that fails
}
