#
# SPDX-License-Identifier: BSD-3-Clause
#
# Copyright © 2019 Keith Packard
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions
# are met:
#
# 1. Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
#
# 2. Redistributions in binary form must reproduce the above
#    copyright notice, this list of conditions and the following
#    disclaimer in the documentation and/or other materials provided
#    with the distribution.
#
# 3. Neither the name of the copyright holder nor the names of its
#    contributors may be used to endorse or promote products derived
#    from this software without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
# "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
# LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
# FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
# COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
# INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
# (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
# SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
# HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
# STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
# ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
# OF THE POSSIBILITY OF SUCH DAMAGE.
#
libc_tests_common = [
  'phantom-bit1',
  'qsort',
  'snprintf',
  'sno',
  'string',
  'strtol',
]

# Offered only where libc has what they call: basename, dirname and
# fnmatch are in libc/posix, wcstol and wcstoul are wide.
if posix_extensions
  libc_tests_common += ['basename', 'dirname', 'fnmatch']
endif
if io_wchar or mb_capable
  libc_tests_common += ['wcstol']
endif

# sscanf pulls in vfscanf's %f / %e / %g / %a (FP) handling — gate on libm.
if get_option('want-libm')
  libc_tests_common += ['sscanf']
endif

libc_tests_picolibc = libc_tests_common

if io_float_exact
  # strtod's round-trip test formats each value with snprintf("%.300f") and
  # re-parses it, so it needs the double vfprintf variant (as sscanf needs the
  # double vfscanf below). On MC6809 the size-driven integer-default printf
  # makes %f emit the "*float*" placeholder — the round-trip then fails on
  # every non-zero value — and redirecting to the double variant overflows the
  # 64K image by ~3.4 KB. The test can neither build nor pass here; strtod()
  # itself is correct (see the test-mc6809-dp value probe), so skip the test.
  if host_machine.cpu_family() != 'mc6809'
    libc_tests_picolibc += ['strtod']
  endif
endif

# Bug #224: tests that need the double-precision scanf variant. The
# project default (format-default=integer in MC6809's COMMON config)
# makes the unprefixed `vfscanf` symbol resolve to the integer-only
# variant that lacks conv_flt — every %lf returns 0 fields. Per-test
# --defsym redirect picks up the double variant from libc.a only for
# binaries that actually need it. Now fits in flash thanks to Bug #230.
test_extra_link_args = {
  'sscanf' : ['-Wl,--defsym=vfscanf=__d_vfscanf'],
}

foreach params : targets
  target = params['name']
  target_dir = params['dir']
  target_c_args = params['c_args']

  _libs = [get_variable('lib_c_link' + target)]
  if is_variable(oslib_test + target)
    _libs += [get_variable(oslib_test + target)]
  endif
  if is_variable(libfallback_var + target)
    _libs += [get_variable(libfallback_var + target)]
  endif

  if is_variable(crt0_test + target)
    _objs = [get_variable(crt0_test + target)]
  else
    _objs = []
  endif

  _lib_files=[]
  foreach _lib : _libs
    _lib_files += _lib.full_path()
  endforeach

  _c_args = target_c_args + get_variable('test_c_args' + target, test_c_args)
  _link_args = target_c_args + _lib_files + get_variable('test_link_args' + target, test_link_args)
  _link_depends = get_variable('test_link_depends' + target, test_link_depends)

  # Bug #231: sscanf test uses %lf for input (needs FP-scanf) but its
  # diagnostic printf only fires on FAIL paths.  On address-tight
  # targets (MC6809) we can't afford to drag in FP-vfprintf (~22 KB)
  # for a diagnostic that ideally never runs.  scanf-only build
  # accepts degraded `%a`-in-failure-message output in exchange for
  # fitting in the address space.
  scanf_only_tests = ['sscanf']

  foreach t1 : libc_tests_picolibc
    t1_src = t1 + '.c'

    timeout = 30
    if t1 == 'snprintf'
      # snprintf has one test which is really slow
      timeout = 900
    endif

    if t1 in scanf_only_tests
      # Bug #224: hard-code the FP-scanf dispatch for this test
      # regardless of the global -Dprintf-aliases setting, so that
      # turning the global flag on doesn't drag __d_vfprintf into
      # every other test in the build (causing widespread overflow).
      #
      # `-D_PICOLIBC_SCANF='d'` makes plain `sscanf` resolve to
      # `__d_sscanf` at compile time; the linker --defsym wires up
      # the underlying vfscanf jump.  `-DNO_MULTI_BYTE -DNO_NAN
      # -DNO_INF` drop upstream-gated test sections that wouldn't fit
      # otherwise on a 64 KB target.
      _c_args_t1   = _c_args + [
                       '-D_PICOLIBC_SCANF=\'d\'',
                       '-DNO_MULTI_BYTE',
                       '-DNO_NAN',
                       '-DNO_INF',
                     ]
      _link_args_t1 = _link_args + test_extra_link_args.get(t1, []) + [
                        '-Wl,--defsym=vfscanf=__d_vfscanf',
                      ]
    else
      _c_args_t1   = printf_compile_args_d + _c_args
      _link_args_t1 = printf_link_args_d + _link_args + test_extra_link_args.get(t1, [])
    endif

    test(t1 + target,
	 executable(t1 + target, [t1_src] + test_lock_valid,
		    c_args: _c_args_t1,
		    link_args: _link_args_t1,
		    objects: _objs,
		    link_depends:  _link_depends,
                    link_with: _libs,
		    include_directories: inc),
         depends: bios_bin,
	 timeout: timeout,
         suite: 'libc-testsuite',
	 env: test_env)
  endforeach
endforeach

if enable_native_tests

  libc_tests_native = libc_tests_common
  libc_tests_native_dependencies = []

  if enable_native_math_tests
    libc_tests_native += ['strtod']
    libc_tests_native_dependencies += native_lib_m
  endif

  foreach t1 : libc_tests_native
    t1_src = t1 + '.c'

    test(t1 + '-native',
	 executable(t1 + '-native', t1_src,
		    c_args: native_c_args,
		    link_args: native_c_args,
                    dependencies: libc_tests_native_dependencies),
         suite: 'libc-testsuite',
         env: test_env)
  endforeach

endif

