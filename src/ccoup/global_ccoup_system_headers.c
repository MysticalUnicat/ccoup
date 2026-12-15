// ccoup
#include "ccoup/global_ccoup_system_headers.h"
#include <stddef.h>
#include "ccoup/struct_ccoup_system_header.h"
/* C11, POSIX and common Linux/glibc names. Each name is listed once, under the
 * header its manual page gives. tests/system.sh checks them all. */
const struct ccoup_system_header ccoup_system_headers[] = {
  {"alloca.h",       "",                                             "alloca"                                                             },
  {"arpa/inet.h",    "",                                             "htonl htons inet_ntop inet_pton ntohl ntohs"                        },
  {"assert.h",       "",                                             "assert static_assert"                                               },
  {"complex.h",      "",                                             "I cabs carg cexp cimag complex conj creal csqrt"                    },
  {"ctype.h",        "",
   "isalnum isalpha isascii isblank iscntrl isdigit isgraph islower "
   "isprint ispunct isspace isupper isxdigit tolower toupper"                                                                             },
  {"dirent.h",       "DIR",
   "DT_BLK DT_CHR DT_DIR DT_FIFO DT_LNK DT_REG DT_SOCK DT_UNKNOWN "
   "alphasort closedir dirent dirfd fdopendir opendir readdir rewinddir "
   "scandir scandirat seekdir telldir versionsort"                                                                                        },
  {"dlfcn.h",        "Dl_info",
   "RTLD_DEFAULT RTLD_GLOBAL RTLD_LAZY RTLD_LOCAL RTLD_NEXT RTLD_NOW "
   "dladdr dlclose dlerror dlopen dlsym"                                                                                                  },
  {"errno.h",        "",
   "E2BIG EACCES EADDRINUSE EADDRNOTAVAIL EAFNOSUPPORT EAGAIN EALREADY "
   "EBADF EBADMSG EBUSY ECANCELED ECHILD ECONNABORTED ECONNREFUSED "
   "ECONNRESET EDEADLK EDESTADDRREQ EDOM EDQUOT EEXIST EFAULT EFBIG "
   "EHOSTUNREACH EIDRM EILSEQ EINPROGRESS EINTR EINVAL EIO EISCONN "
   "EISDIR ELOOP EMFILE EMLINK EMSGSIZE ENAMETOOLONG ENETDOWN ENETRESET "
   "ENETUNREACH ENFILE ENOBUFS ENODATA ENODEV ENOENT ENOEXEC ENOLCK "
   "ENOLINK ENOMEM ENOMSG ENOPROTOOPT ENOSPC ENOSYS ENOTCONN ENOTDIR "
   "ENOTEMPTY ENOTRECOVERABLE ENOTSOCK ENOTSUP ENOTTY ENXIO EOPNOTSUPP "
   "EOVERFLOW EOWNERDEAD EPERM EPIPE EPROTO EPROTONOSUPPORT EPROTOTYPE "
   "ERANGE EROFS ESPIPE ESRCH ESTALE ETIMEDOUT ETXTBSY EWOULDBLOCK EXDEV "
   "errno program_invocation_name program_invocation_short_name"                                                                          },
  {"fcntl.h",        "",
   "AT_EACCESS AT_EMPTY_PATH AT_FDCWD AT_REMOVEDIR AT_SYMLINK_FOLLOW "
   "AT_SYMLINK_NOFOLLOW FD_CLOEXEC F_DUPFD F_DUPFD_CLOEXEC F_GETFD "
   "F_GETFL F_GETLK F_RDLCK F_SETFD F_SETFL F_SETLK F_SETLKW F_UNLCK "
   "F_WRLCK O_ACCMODE O_APPEND O_ASYNC O_CLOEXEC O_CREAT O_DIRECT "
   "O_DIRECTORY O_DSYNC O_EXCL O_NOCTTY O_NOFOLLOW O_NONBLOCK O_PATH "
   "O_RDONLY O_RDWR O_SYNC O_TMPFILE O_TRUNC O_WRONLY creat fallocate "
   "fcntl flock open openat posix_fadvise posix_fallocate"                                                                                },
  {"fenv.h",         "fenv_t fexcept_t",
   "FE_ALL_EXCEPT FE_DIVBYZERO FE_DOWNWARD FE_INEXACT FE_INVALID "
   "FE_OVERFLOW FE_TONEAREST FE_TOWARDZERO FE_UNDERFLOW FE_UPWARD "
   "feclearexcept fegetround feraiseexcept fesetround fetestexcept"                                                                       },
  {"float.h",        "",
   "DBL_DIG DBL_EPSILON DBL_MANT_DIG DBL_MAX DBL_MIN FLT_DIG FLT_EPSILON "
   "FLT_MANT_DIG FLT_MAX FLT_MIN FLT_RADIX LDBL_DIG LDBL_EPSILON "
   "LDBL_MANT_DIG LDBL_MAX LDBL_MIN"                                                                                                      },
  {"fnmatch.h",      "",
   "FNM_CASEFOLD FNM_NOESCAPE FNM_NOMATCH FNM_PATHNAME FNM_PERIOD "
   "fnmatch"                                                                                                                              },
  {"ftw.h",          "",                                             "FTW_D FTW_DEPTH FTW_F FTW_MOUNT FTW_NS FTW_PHYS FTW_SL FTW ftw nftw"},
  {"getopt.h",       "",
   "getopt_long getopt_long_only no_argument option optional_argument "
   "required_argument"                                                                                                                    },
  {"glob.h",         "glob_t",
   "GLOB_ABORTED GLOB_APPEND GLOB_BRACE GLOB_ERR GLOB_MARK GLOB_NOCHECK GLOB_NOMATCH "
   "GLOB_NOSORT GLOB_NOSPACE GLOB_TILDE glob globfree"                                                                                    },
  {"grp.h",          "",
   "getgrgid getgrgid_r getgrnam getgrnam_r getgrouplist group "
   "initgroups setgroups"                                                                                                                 },
  {"inttypes.h",     "imaxdiv_t",
   "PRId16 PRId32 PRId64 PRId8 PRIdMAX PRIdPTR PRIi32 PRIi64 PRIo32 "
   "PRIo64 PRIu16 PRIu32 PRIu64 PRIu8 PRIuMAX PRIuPTR PRIx16 PRIx32 "
   "PRIx64 PRIx8 PRIxMAX PRIxPTR PRIX32 PRIX64 SCNd32 SCNd64 SCNu32 "
   "SCNu64 SCNx32 SCNx64 imaxabs strtoimax strtoumax"                                                                                     },
  {"langinfo.h",     "",                                             "CODESET nl_langinfo"                                                },
  {"libgen.h",       "",                                             "dirname"                                                            },
  {"limits.h",       "",
   "CHAR_BIT CHAR_MAX CHAR_MIN INT_MAX INT_MIN IOV_MAX LLONG_MAX "
   "LLONG_MIN LONG_MAX LONG_MIN MB_LEN_MAX NAME_MAX PATH_MAX PIPE_BUF "
   "SCHAR_MAX SCHAR_MIN SHRT_MAX SHRT_MIN SSIZE_MAX UCHAR_MAX UINT_MAX "
   "ULLONG_MAX ULONG_MAX USHRT_MAX"                                                                                                       },
  {"locale.h",       "locale_t",
   "LC_ALL LC_COLLATE LC_CTYPE LC_MONETARY LC_NUMERIC LC_TIME lconv "
   "localeconv newlocale setlocale uselocale"                                                                                             },
  {"math.h",         "double_t float_t",
   "HUGE_VAL INFINITY M_E M_LN10 M_LN2 M_LOG10E M_LOG2E M_PI M_PI_2 "
   "M_PI_4 M_SQRT1_2 M_SQRT2 NAN acos acosf acosh asin asinf asinh atan "
   "atan2 atan2f atanf atanh cbrt cbrtf ceil ceilf ceill copysign "
   "copysignf cos cosf cosh coshf erf erfc exp exp2 exp2f expf expm1 "
   "fabs fabsf fabsl fdim floor floorf floorl fma fmaf fmax fmaxf fmin "
   "fminf fmod fmodf fpclassify frexp frexpf hypot hypotf ilogb isfinite "
   "isgreater isinf isless isnan isnormal isunordered ldexp ldexpf "
   "lgamma llrint llround log log10 log10f log1p log2 log2f logb logf "
   "lrint lrintf lround lroundf modf modff nan nearbyint nextafter "
   "nextafterf pow powf powl remainder rint rintf round roundf scalbn "
   "signbit sin sincos sinf sinh sinhf sqrt sqrtf sqrtl tan tanf tanh "
   "tanhf tgamma trunc truncf"                                                                                                            },
  {"netdb.h",        "",
   "AI_PASSIVE addrinfo freeaddrinfo gai_strerror getaddrinfo "
   "gethostbyname getnameinfo hostent"                                                                                                    },
  {"netinet/in.h",   "in_addr_t in_port_t",
   "INADDR_ANY INADDR_LOOPBACK IPPROTO_IP IPPROTO_IPV6 IPPROTO_TCP "
   "IPPROTO_UDP in6_addr in6addr_any in6addr_loopback in_addr "
   "sockaddr_in sockaddr_in6"                                                                                                             },
  {"netinet/tcp.h",  "",                                             "TCP_KEEPIDLE TCP_NODELAY"                                           },
  {"poll.h",         "nfds_t",                                       "POLLERR POLLHUP POLLIN POLLNVAL POLLOUT POLLPRI poll pollfd ppoll"  },
  {"pthread.h",
   "pthread_attr_t pthread_barrier_t pthread_cond_t pthread_condattr_t "
   "pthread_key_t pthread_mutex_t pthread_mutexattr_t pthread_once_t "
   "pthread_rwlock_t pthread_spinlock_t pthread_t",                  "PTHREAD_COND_INITIALIZER PTHREAD_CREATE_DETACHED "
   "PTHREAD_MUTEX_INITIALIZER PTHREAD_MUTEX_RECURSIVE PTHREAD_ONCE_INIT "
   "PTHREAD_RWLOCK_INITIALIZER pthread_attr_destroy pthread_attr_init "
   "pthread_attr_setdetachstate pthread_attr_setstacksize "
   "pthread_barrier_destroy pthread_barrier_init pthread_barrier_wait "
   "pthread_cancel pthread_cond_broadcast pthread_cond_destroy "
   "pthread_cond_init pthread_cond_signal pthread_cond_timedwait "
   "pthread_cond_wait pthread_create pthread_detach pthread_equal "
   "pthread_exit pthread_getspecific pthread_join pthread_key_create "
   "pthread_key_delete pthread_mutex_destroy pthread_mutex_init "
   "pthread_mutex_lock pthread_mutex_trylock pthread_mutex_unlock "
   "pthread_mutexattr_destroy pthread_mutexattr_init "
   "pthread_mutexattr_settype pthread_once pthread_rwlock_destroy "
   "pthread_rwlock_init pthread_rwlock_rdlock pthread_rwlock_unlock "
   "pthread_rwlock_wrlock pthread_self pthread_setname_np "
   "pthread_setspecific pthread_spin_init pthread_spin_lock "
   "pthread_spin_unlock"                                                               },
  {"pwd.h",          "",                                             "getpwnam getpwnam_r getpwuid getpwuid_r passwd"                     },
  {"regex.h",        "regex_t regmatch_t regoff_t",
   "REG_EXTENDED REG_ICASE REG_NEWLINE REG_NOMATCH REG_NOSUB regcomp "
   "regerror regexec regfree"                                                                                                             },
  {"sched.h",        "cpu_set_t",
   "CPU_COUNT CPU_ISSET CPU_SET CPU_ZERO SCHED_FIFO SCHED_OTHER SCHED_RR "
   "sched_getaffinity sched_getcpu sched_param sched_setaffinity "
   "sched_setscheduler sched_yield"                                                                                                       },
  {"semaphore.h",    "sem_t",
   "SEM_FAILED sem_close sem_destroy sem_getvalue sem_init sem_open "
   "sem_post sem_timedwait sem_trywait sem_unlink sem_wait"                                                                               },
  {"setjmp.h",       "jmp_buf sigjmp_buf",                           "longjmp setjmp siglongjmp sigsetjmp"                                },
  {"signal.h",       "sig_atomic_t siginfo_t sigset_t stack_t",
   "SA_NOCLDSTOP SA_NOCLDWAIT SA_NODEFER SA_ONSTACK SA_RESETHAND "
   "SA_RESTART SA_SIGINFO SIGABRT SIGALRM SIGBUS SIGCHLD SIGCONT SIGFPE "
   "SIGHUP SIGILL SIGINT SIGIO SIGKILL SIGPIPE SIGPROF SIGQUIT SIGRTMAX "
   "SIGRTMIN SIGSEGV SIGSTOP SIGSYS SIGTERM SIGTRAP SIGTSTP SIGTTIN "
   "SIGTTOU SIGURG SIGUSR1 SIGUSR2 SIGVTALRM SIGWINCH SIG_BLOCK SIG_DFL "
   "SIG_ERR SIG_IGN SIG_SETMASK SIG_UNBLOCK kill killpg pthread_kill "
   "pthread_sigmask raise sigaction sigaddset sigaltstack sigdelset "
   "sigemptyset sigevent sigfillset sigismember signal sigpending "
   "sigprocmask sigsuspend sigtimedwait sigval sigwait sigwaitinfo"                                                                       },
  {"spawn.h",        "posix_spawn_file_actions_t posix_spawnattr_t",
   "posix_spawn posix_spawn_file_actions_addclose "
   "posix_spawn_file_actions_adddup2 posix_spawn_file_actions_addopen "
   "posix_spawn_file_actions_destroy posix_spawn_file_actions_init "
   "posix_spawnattr_destroy posix_spawnattr_init posix_spawnp"                                                                            },
  {"stdalign.h",     "",                                             "alignas alignof"                                                    },
  {"stdarg.h",       "va_list",                                      "va_arg va_copy va_end va_start"                                     },
  {"stdatomic.h",
   "atomic_bool atomic_flag atomic_int atomic_intptr_t atomic_long "
   "atomic_size_t atomic_uint atomic_uintptr_t atomic_ullong "
   "atomic_ulong memory_order",                                      "ATOMIC_FLAG_INIT atomic_compare_exchange_strong "
   "atomic_compare_exchange_strong_explicit atomic_compare_exchange_weak "
   "atomic_compare_exchange_weak_explicit atomic_exchange "
   "atomic_exchange_explicit atomic_fetch_add atomic_fetch_add_explicit "
   "atomic_fetch_and atomic_fetch_or atomic_fetch_sub "
   "atomic_fetch_sub_explicit atomic_fetch_xor atomic_flag_clear "
   "atomic_flag_test_and_set atomic_init atomic_load "
   "atomic_load_explicit atomic_signal_fence atomic_store "
   "atomic_store_explicit atomic_thread_fence memory_order_acq_rel "
   "memory_order_acquire memory_order_consume memory_order_relaxed "
   "memory_order_release memory_order_seq_cst"                                                             },
  {"stdbool.h",      "",                                             "bool false true"                                                    },
  {"stddef.h",       "max_align_t ptrdiff_t size_t wchar_t",         "NULL offsetof"                                                      },
  {"stdint.h",
   "int16_t int32_t int64_t int8_t int_fast16_t int_fast32_t "
   "int_fast64_t int_fast8_t int_least16_t int_least32_t int_least64_t "
   "int_least8_t intmax_t intptr_t uint16_t uint32_t uint64_t uint8_t "
   "uint_fast16_t uint_fast32_t uint_fast64_t uint_fast8_t "
   "uint_least16_t uint_least32_t uint_least64_t uint_least8_t uintmax_t "
   "uintptr_t",                                                      "INT16_C INT16_MAX INT16_MIN INT32_C INT32_MAX INT32_MIN INT64_C "
   "INT64_MAX INT64_MIN INT8_C INT8_MAX INT8_MIN INTMAX_C INTMAX_MAX "
   "INTMAX_MIN INTPTR_MAX INTPTR_MIN PTRDIFF_MAX PTRDIFF_MIN SIZE_MAX "
   "UINT16_C UINT16_MAX UINT32_C UINT32_MAX UINT64_C UINT64_MAX UINT8_C "
   "UINT8_MAX UINTMAX_C UINTMAX_MAX UINTPTR_MAX WCHAR_MAX WCHAR_MIN"                                                       },
  {"stdio.h",        "FILE fpos_t",
   "BUFSIZ EOF FILENAME_MAX FOPEN_MAX L_tmpnam P_tmpdir SEEK_CUR "
   "SEEK_END SEEK_SET TMP_MAX _IOFBF _IOLBF _IONBF asprintf clearerr "
   "ctermid dprintf fclose fdopen feof ferror fflush fgetc fgetpos fgets "
   "fileno flockfile fmemopen fopen fopencookie fprintf fputc fputs "
   "fread freopen fscanf fseek fseeko fsetpos ftell ftello funlockfile "
   "fwrite getc getc_unlocked getchar getchar_unlocked getdelim getline "
   "open_memstream pclose perror popen printf putc putc_unlocked putchar "
   "putchar_unlocked puts remove rename renameat renameat2 rewind scanf "
   "setbuf setlinebuf setvbuf snprintf sprintf sscanf stderr stdin "
   "stdout tmpfile tmpnam ungetc vasprintf vdprintf vfprintf vfscanf "
   "vprintf vscanf vsnprintf vsprintf vsscanf"                                                                                            },
  {"stdlib.h",       "div_t ldiv_t lldiv_t",
   "EXIT_FAILURE EXIT_SUCCESS MB_CUR_MAX RAND_MAX abort abs "
   "aligned_alloc arc4random at_quick_exit atexit atof atoi atol atoll "
   "bsearch calloc clearenv div drand48 exit free getenv getloadavg "
   "grantpt labs ldiv llabs lldiv lrand48 malloc mblen mbstowcs mbtowc "
   "mkdtemp mkostemp mkstemp mkstemps posix_memalign posix_openpt "
   "ptsname putenv qsort qsort_r quick_exit rand rand_r random realloc "
   "reallocarray realpath secure_getenv setenv srand srand48 srandom "
   "strtod strtof strtol strtold strtoll strtoul strtoull system "
   "unlockpt unsetenv wcstombs wctomb"                                                                                                    },
  {"stdnoreturn.h",  "",                                             "noreturn"                                                           },
  {"string.h",       "",
   "basename explicit_bzero memccpy memchr memcmp memcpy memmem memmove "
   "mempcpy memrchr memset stpcpy stpncpy strcasestr strcat strchr "
   "strchrnul strcmp strcoll strcpy strcspn strdup strdupa strerror "
   "strerror_r strlcat strlcpy strlen strncat strncmp strncpy strndup "
   "strndupa strnlen strpbrk strrchr strsep strsignal strspn strstr "
   "strtok strtok_r strverscmp strxfrm"                                                                                                   },
  {"strings.h",      "",                                             "bcmp bcopy bzero ffs ffsl ffsll index rindex strcasecmp strncasecmp"},
  {"sys/epoll.h",    "",
   "EPOLLERR EPOLLET EPOLLHUP EPOLLIN EPOLLONESHOT EPOLLOUT EPOLLRDHUP "
   "EPOLL_CLOEXEC EPOLL_CTL_ADD EPOLL_CTL_DEL EPOLL_CTL_MOD epoll_create "
   "epoll_create1 epoll_ctl epoll_data epoll_event epoll_pwait "
   "epoll_wait"                                                                                                                           },
  {"sys/eventfd.h",  "eventfd_t",                                    "EFD_CLOEXEC EFD_NONBLOCK EFD_SEMAPHORE eventfd"                     },
  {"sys/file.h",     "",                                             "LOCK_EX LOCK_NB LOCK_SH LOCK_UN"                                    },
  {"sys/inotify.h",  "",
   "IN_ACCESS IN_ALL_EVENTS IN_ATTRIB IN_CLOEXEC IN_CLOSE_NOWRITE "
   "IN_CLOSE_WRITE IN_CREATE IN_DELETE IN_DELETE_SELF IN_MODIFY "
   "IN_MOVED_FROM IN_MOVED_TO IN_MOVE_SELF IN_NONBLOCK IN_OPEN "
   "inotify_add_watch inotify_event inotify_init inotify_init1 "
   "inotify_rm_watch"                                                                                                                     },
  {"sys/ioctl.h",    "",                                             "FIONREAD TIOCGWINSZ TIOCSCTTY TIOCSWINSZ ioctl winsize"             },
  {"sys/mman.h",     "",
   "MADV_DONTNEED MADV_HUGEPAGE MADV_SEQUENTIAL MADV_WILLNEED "
   "MAP_ANONYMOUS MAP_FAILED MAP_FIXED MAP_NORESERVE MAP_POPULATE "
   "MAP_PRIVATE MAP_SHARED MAP_STACK MREMAP_MAYMOVE MS_ASYNC MS_SYNC "
   "PROT_EXEC PROT_NONE PROT_READ PROT_WRITE madvise memfd_create mlock "
   "mlockall mmap mprotect mremap msync munlock munmap shm_open "
   "shm_unlink"                                                                                                                           },
  {"sys/mount.h",    "",                                             "MS_BIND MS_NOSUID MS_RDONLY mount umount umount2"                   },
  {"sys/random.h",   "",                                             "GRND_NONBLOCK GRND_RANDOM getentropy getrandom"                     },
  {"sys/resource.h", "rlim_t",
   "PRIO_PROCESS RLIMIT_AS RLIMIT_CORE RLIMIT_CPU RLIMIT_DATA "
   "RLIMIT_NOFILE RLIMIT_NPROC RLIMIT_STACK RLIM_INFINITY "
   "RUSAGE_CHILDREN RUSAGE_SELF RUSAGE_THREAD getpriority getrlimit "
   "getrusage rlimit rusage setpriority setrlimit"                                                                                        },
  {"sys/select.h",   "fd_set",                                       "FD_CLR FD_ISSET FD_SET FD_SETSIZE FD_ZERO pselect select"           },
  {"sys/sendfile.h", "",                                             "sendfile"                                                           },
  {"sys/signalfd.h", "",                                             "SFD_CLOEXEC SFD_NONBLOCK signalfd signalfd_siginfo"                 },
  {"sys/socket.h",   "sa_family_t socklen_t",
   "AF_INET AF_INET6 AF_UNIX AF_UNSPEC CMSG_DATA CMSG_FIRSTHDR CMSG_LEN "
   "CMSG_NXTHDR CMSG_SPACE MSG_CTRUNC MSG_DONTWAIT MSG_NOSIGNAL MSG_PEEK "
   "MSG_TRUNC MSG_WAITALL SCM_RIGHTS SHUT_RD SHUT_RDWR SHUT_WR "
   "SOCK_CLOEXEC SOCK_DGRAM SOCK_NONBLOCK SOCK_RAW SOCK_SEQPACKET "
   "SOCK_STREAM SOL_SOCKET SOMAXCONN SO_BROADCAST SO_ERROR SO_KEEPALIVE "
   "SO_LINGER SO_PEERCRED SO_RCVBUF SO_RCVTIMEO SO_REUSEADDR "
   "SO_REUSEPORT SO_SNDBUF SO_SNDTIMEO SO_TYPE accept accept4 bind "
   "cmsghdr connect getpeername getsockname getsockopt linger listen "
   "msghdr recv recvfrom recvmsg send sendmsg sendto setsockopt shutdown "
   "sockaddr sockaddr_storage socket socketpair ucred"                                                                                    },
  {"sys/stat.h",     "",
   "S_IFBLK S_IFCHR S_IFDIR S_IFIFO S_IFLNK S_IFMT S_IFREG S_IFSOCK "
   "S_IRGRP S_IROTH S_IRUSR S_IRWXG S_IRWXO S_IRWXU S_ISBLK S_ISCHR "
   "S_ISDIR S_ISFIFO S_ISGID S_ISLNK S_ISREG S_ISSOCK S_ISUID S_ISVTX "
   "S_IWGRP S_IWOTH S_IWUSR S_IXGRP S_IXOTH S_IXUSR UTIME_NOW UTIME_OMIT "
   "chmod fchmod fchmodat fstat fstatat futimens lstat mkdir mkdirat "
   "mkfifo mkfifoat mknod mknodat stat statx umask utimensat"                                                                             },
  {"sys/statvfs.h",  "",                                             "fstatvfs statvfs"                                                   },
  {"sys/time.h",     "",
   "ITIMER_PROF ITIMER_REAL ITIMER_VIRTUAL getitimer gettimeofday "
   "itimerval setitimer settimeofday timeradd timercmp timersub timeval "
   "utimes"                                                                                                                               },
  {"sys/timerfd.h",  "",
   "TFD_CLOEXEC TFD_NONBLOCK TFD_TIMER_ABSTIME timerfd_create "
   "timerfd_gettime timerfd_settime"                                                                                                      },
  {"sys/types.h",
   "blkcnt_t blksize_t dev_t gid_t id_t ino_t key_t mode_t nlink_t off_t "
   "pid_t ssize_t suseconds_t uid_t useconds_t",                     ""                                                                   },
  {"sys/uio.h",      "",                                             "iovec preadv process_vm_readv pwritev readv writev"                 },
  {"sys/un.h",       "",                                             "sockaddr_un"                                                        },
  {"sys/utsname.h",  "",                                             "uname utsname"                                                      },
  {"sys/wait.h",     "",
   "WCONTINUED WCOREDUMP WEXITSTATUS WIFCONTINUED WIFEXITED WIFSIGNALED "
   "WIFSTOPPED WNOHANG WSTOPSIG WTERMSIG WUNTRACED wait wait4 waitid "
   "waitpid"                                                                                                                              },
  {"sys/xattr.h",    "",
   "fgetxattr fsetxattr getxattr lgetxattr listxattr llistxattr "
   "lsetxattr removexattr setxattr"                                                                                                       },
  {"syslog.h",       "",
   "LOG_CONS LOG_DAEMON LOG_DEBUG LOG_ERR LOG_INFO LOG_NOTICE LOG_PID "
   "LOG_USER LOG_WARNING closelog openlog syslog vsyslog"                                                                                 },
  {"termios.h",      "cc_t speed_t tcflag_t",
   "BRKINT CS8 ECHO ECHOE ECHOK ECHONL ICANON ICRNL IEXTEN INPCK ISIG "
   "ISTRIP IXON OPOST TCSADRAIN TCSAFLUSH TCSANOW VMIN VTIME cfgetispeed "
   "cfgetospeed cfmakeraw cfsetispeed cfsetospeed tcdrain tcflush "
   "tcgetattr tcsendbreak tcsetattr termios"                                                                                              },
  {"threads.h",      "cnd_t mtx_t once_flag thrd_t tss_t",
   "ONCE_FLAG_INIT call_once cnd_broadcast cnd_destroy cnd_init "
   "cnd_signal cnd_wait mtx_destroy mtx_init mtx_lock mtx_plain "
   "mtx_unlock thrd_create thrd_current thrd_exit thrd_join thrd_sleep "
   "thrd_success thrd_yield thread_local tss_create tss_get tss_set"                                                                      },
  {"time.h",         "clock_t clockid_t time_t timer_t",
   "CLOCKS_PER_SEC CLOCK_BOOTTIME CLOCK_MONOTONIC CLOCK_MONOTONIC_RAW "
   "CLOCK_PROCESS_CPUTIME_ID CLOCK_REALTIME CLOCK_THREAD_CPUTIME_ID "
   "TIMER_ABSTIME TIME_UTC asctime asctime_r clock clock_getres "
   "clock_gettime clock_nanosleep clock_settime ctime ctime_r difftime "
   "gmtime gmtime_r itimerspec localtime localtime_r mktime nanosleep "
   "strftime strptime time timegm timer_create timer_delete "
   "timer_gettime timer_settime timespec timespec_get tm tzset"                                                                           },
  {"uchar.h",        "char16_t char32_t",                            "c16rtomb c32rtomb mbrtoc16 mbrtoc32"                                },
  {"unistd.h",       "",
   "F_OK R_OK STDERR_FILENO STDIN_FILENO STDOUT_FILENO W_OK X_OK "
   "_SC_CLK_TCK _SC_NPROCESSORS_CONF _SC_NPROCESSORS_ONLN _SC_OPEN_MAX "
   "_SC_PAGESIZE _SC_PAGE_SIZE _exit access alarm brk chdir chown chroot "
   "close confstr copy_file_range daemon dup dup2 dup3 environ "
   "euidaccess execl execle execlp execv execve execvp execvpe faccessat "
   "fchdir fchown fchownat fdatasync fexecve fork fpathconf fsync "
   "ftruncate getcwd getegid geteuid getgid getgroups gethostname "
   "getlogin getopt getpagesize getpgid getpgrp getpid getppid getsid "
   "gettid getuid isatty lchown link linkat lockf lseek nice optarg "
   "opterr optind optopt pathconf pause pipe pipe2 pread pwrite read "
   "readlink readlinkat rmdir sbrk setegid seteuid setgid "
   "sethostname setpgid setregid setresuid setreuid setsid setuid sleep "
   "symlink symlinkat sync syncfs syscall sysconf tcgetpgrp tcsetpgrp "
   "truncate ttyname ttyname_r unlink unlinkat usleep vfork write"                                                                        },
  {"utime.h",        "",                                             "utimbuf utime"                                                      },
  {"wchar.h",        "mbstate_t wint_t",
   "WEOF btowc fgetwc fgetws fputwc fputws fwide fwprintf getwc getwchar "
   "mbrlen mbrtowc mbsinit mbsrtowcs putwc putwchar swprintf vswprintf "
   "wcrtomb wcscat wcschr wcscmp wcscpy wcsdup wcslen wcsncmp wcsncpy "
   "wcsrchr wcsrtombs wcsstr wcstod wcstok wcstol wcstoul wcwidth "
   "wmemchr wmemcmp wmemcpy wmemmove wmemset wprintf"                                                                                     },
  {"wctype.h",       "wctrans_t wctype_t",
   "iswalnum iswalpha iswblank iswcntrl iswctype iswdigit iswgraph "
   "iswlower iswprint iswpunct iswspace iswupper iswxdigit towlower "
   "towupper"                                                                                                                             },
  {NULL,             NULL,                                           NULL                                                                 },
};
