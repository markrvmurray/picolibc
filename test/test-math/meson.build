#
# SPDX-License-Identifier: BSD-3-Clause
#
# Copyright © 2025 Keith Packard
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

# MC6809 / cross-target convenience: the entire test-math suite needs
# libm and FP support. When picolibc is configured with
# `-Dwant-libm=false` (e.g. for the MC6809 backend bring-up where FP
# is not yet a release target), short-circuit the whole subdir so
# the tests don't even attempt to compile. Avoids spurious clang
# IR-verifier crashes on FP code that the MC6809 backend can't model
# yet, and removes recurring build friction.
if not get_option('want-libm')
  subdir_done()
endif

tests_real_trig = [
  'test-acos',
  'test-acosh',
  'test-acospi',
  'test-asin',
  'test-asinh',
  'test-asinpi',
  'test-atan',
  'test-atan2',
  'test-atanh',
  'test-atanpi',
  'test-atan2pi',
  'test-cos',
  'test-cosh',
  'test-cospi',
  'test-sin',
  'test-sincos-cos',
  'test-sincos-sin',
  'test-sinh',
  'test-sinpi',
  'test-tan',
  'test-tanh',
  'test-tanpi',
]

tests_real_exp = [
  'test-compoundn',
  'test-exp',
  'test-exp10',
  'test-exp2',
  'test-expm1',
  'test-exp10m1',
  'test-exp2m1',
  'test-log',
  'test-log10',
  'test-logp1',
  'test-log10p1',
  'test-log2p1',
  'test-log2',
  'test-pow',
  'test-pown',
  'test-powr',
  'test-rootn',
]

tests_real_narrow = [
  'test-fadd',
  'test-fsub',
  'test-fmul',
  'test-fdiv',
  'test-fsqrt',
  'test-ffma',
  'test-dadd',
  'test-dsub',
  'test-dmul',
  'test-ddiv',
  'test-dsqrt',
  'test-dfma',
]

tests_real_other = [
  'test-add',
  'test-canonicalize',
  'test-cbrt',
  'test-ceil',
  'test-erf',
  'test-erfc',
  'test-floor',
  'test-fromfp',
  'test-fromfpx',
  'test-hypot',
  'test-iseqsig',
  'test-j0',
  'test-j1',
  'test-jn',
  'test-y0',
  'test-y1',
  'test-yn',
  'test-lgamma',
  'test-nextafter',
  'test-nextdown',
  'test-nextup',
  'test-remainder',
  'test-remquo-quo',
  'test-round',
  'test-roundeven',
  'test-rsqrt',
  'test-setpayload',
  'test-setpayloadsig',
  'test-sqrt',
  'test-tgamma',
  'test-totalorder',
  'test-totalordermag',
  'test-ufromfp',
  'test-ufromfpx',
]

tests_complex_trig = [
  'test-cacos',
  'test-cacosh',
  'test-casin',
  'test-casinh',
  'test-catan',
  'test-catanh',
  'test-ccos',
  'test-ccosh',
  'test-csin',
  'test-csinh',
  'test-ctan',
  'test-ctanh'
]

tests_complex_exp = [
  'test-cexp',
  'test-clog',
  'test-cpow'
]

tests_complex_other = [
  'test-csqrt',
  'test-csqrt-special',
  'test-complex-funcs',
  'test-tgmath',
]

tests_other = [
  'test-fenv',
  'test-fenv-names',
  'test-fma',
  'test-fp-fast-fma',
  'test-long-double',
  'test-math-errhandling',
  'test-math_h',
  'test-math-funcs',
  'test-narrow-fenv',
  'test-rounding-mode',
  'test-scalbn',
  ]

tests = tests_real_trig + tests_real_exp + tests_real_narrow + tests_real_other
tests += tests_complex_trig + tests_complex_exp + tests_complex_other
tests += tests_other

functions = [ 'acos', 'acosh', 'acospi', 'asin', 'asinh', 'asinpi',
              'atan', 'atanh', 'atanpi', 'cbrt', 'ceil', 'cos',
              'cosh', 'cospi', 'erf', 'erfc', 'exp', 'exp10', 'exp2',
              'expm1', 'exp10m1', 'exp2m1', 'floor', 'j0', 'j1',
              'lgamma', 'log', 'log10', 'logp1', 'log2', 'log10p1',
              'log2p1', 'round', 'roundeven', 'rsqrt', 'sin', 'sinpi',
              'sincos_cos', 'sincos_sin', 'sinh', 'sqrt', 'tan',
              'tanh', 'tanpi', 'tgamma', 'y0', 'y1', ]

test_extra_libs = {}

test_extra_src = {
  'test-rounding-mode': files(['test-rounding-mode-sub.c']),
  }

test_extra_c_args = {
  'test-math-errhandling': arg_fnobuiltin,
  'test-narrow-fenv': arg_fnobuiltin,
  'test-rounding-mode': arg_fnobuiltin
}

test_args = {}

# glibc lacks the POSIX.1-2024 M_ constants
test_skip_native = [
  'test-math_h',
]

# Memory-constrained-target knob (option `tests-math-tiny`): when
# enabled, each test-*.h vector header gates its near-zero
# identity-return and beyond-saturation cases behind
# PICOLIBC_TINY_TEST, keeping only the algorithm-exercising middle
# band.  Buys back ~hundreds of bytes of .rodata per math test
# binary — enough to land Os-fp / Os-hd6309 test-math ELFs inside
# MC6809's 16-bit address space.
tiny_test_c_args = []
if get_option('tests-math-tiny')
  tiny_test_c_args = ['-DPICOLIBC_TINY_TEST']
endif

# Bug #336: the libm conformance binaries are dominated by their
# {input,expected} vector tables (~11 KB of .rodata) and overflow
# MC6809's 64 KB.  Rather than drop test points, split the listed tests
# into N binaries, each compiling only a round-robin 1/N slice of the
# vector entries (split-vectors.awk) so the other slices' .rodata is
# never emitted.  Every entry is still exercised, just across N runs.
# Map: test name -> partition count.  Extend as the bench shows a test
# still over 64 K; 2-way clears the current overflow (~2.7 KB at Oz-fp).
math_partitions = {
  'test-exp': 2,
  # Bug #356: test-ceil/test-floor carry 25776 vector entries — each
  # binary32/binary64 global alone exceeds the 16-bit address space.
  # 50-way (~516 entries/slice) lands them at the size-optimized and
  # release -fp tiers (Os/Oz/O2/O1).  The heaviest unoptimized tiers
  # (Og/O0/O3/Ofast-fp) stay oversized: there the ~16K double-printf
  # dominates .text, not the vectors — a leaner test output (#353), not
  # more partitioning, is what would land those.
  'test-ceil': 50,
  'test-floor': 50,
}

math_should_fail = [
]

math_slices = {}
if math_partitions.keys().length() > 0
  awk_prog = find_program('awk')
  foreach t1 : tests
    nparts = math_partitions.get(t1, 1)
    if nparts > 1
      slices = []
      foreach p : range(nparts)
        slices += custom_target(t1 + '-slice-@0@'.format(p),
                                input: t1 + '.h',
                                output: t1 + '-p@0@of@1@.h'.format(p, nparts),
                                capture: true,
                                command: [awk_prog,
                                          '-v', 'part=@0@'.format(p),
                                          '-v', 'n=@0@'.format(nparts),
                                          '-f', files('split-vectors.awk'),
                                          '@INPUT@'])
      endforeach
      math_slices += { t1: slices }
    endif
  endforeach
endif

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

  _lib_files=[]
  foreach _lib : _libs
    _lib_files += _lib.full_path()
  endforeach

  if is_variable(crt0_test + target)
    _objs = [get_variable(crt0_test + target)]
  else
    _objs = []
  endif

  _c_args = target_c_args + get_variable('test_c_args' + target, test_c_args) + tiny_test_c_args
  _link_args = target_c_args + _lib_files + get_variable('test_link_args' + target, test_link_args)
  _link_depends = get_variable('test_link_depends' + target, test_link_depends) + _libs
  foreach t1 : tests
    t1_src = t1 + '.c'
    nparts = math_partitions.get(t1, 1)
    if nparts == 1
      test_file_name_arg=['-DTEST_FILE_NAME="' + t1.replace('-', '_') + target.replace('-', '_') + '.txt"']

      test(t1 + target,
	 executable(t1 + target, [t1_src] + test_extra_src.get(t1, []) + test_lock_valid,
		    c_args: printf_compile_args_d + test_file_name_arg + test_extra_c_args.get(t1, []) + _c_args,
		    link_args: printf_link_args_d + _link_args,
		    objects: _objs,
		    link_depends:  _link_depends,
                    link_with: test_extra_libs.get(t1, []),
		    include_directories: inc),
         depends: bios_bin,
	 timeout: 120,
         suite: 'test-math',
         should_fail: t1 in math_should_fail,
	 env: test_env)
    else
      # Bug #336: build one binary per round-robin vector slice.
      foreach p : range(nparts)
        slice = math_slices[t1][p]
        sname = t1 + '-p@0@'.format(p)
        test_file_name_arg=['-DTEST_FILE_NAME="' + sname.replace('-', '_') + target.replace('-', '_') + '.txt"']
        slice_arg='-DTEST_VECTORS_SLICE="@0@"'.format(slice.full_path())

        test(sname + target,
	   executable(sname + target,
		      [t1_src] + test_extra_src.get(t1, []) + test_lock_valid + [slice],
		      c_args: printf_compile_args_d + test_file_name_arg + test_extra_c_args.get(t1, []) + _c_args + [slice_arg],
		      link_args: printf_link_args_d + _link_args,
		      objects: _objs,
		      link_depends:  _link_depends,
                      link_with: test_extra_libs.get(t1, []),
		      include_directories: inc),
           depends: bios_bin,
	   timeout: 60,
           suite: 'test-math',
	   env: test_env)
      endforeach
    endif
  endforeach

  if enable_exhaustive_math_tests
    foreach f : functions
      test_name = 'test-math-compare-' + f + target
      test_function_name_arg=['-DTEST_FUNC=' + f]
      test(test_name,
           executable(test_name, 'test-math-compare.c',
                      c_args: printf_compile_args_d + test_function_name_arg + test_extra_c_args.get(test_name, []) + _c_args,
                      link_args: printf_link_args_d + _link_args,
                      objects: _objs,
                      link_depends: _link_depends,
                      link_with: test_extra_libs.get(test_name, []),
                      include_directories: inc),
           depends: bios_bin,
	   timeout: 7200,
           suite: 'test-math-compare',
	   env: test_env)
    endforeach
  endif

endforeach

if enable_native_math_tests

  foreach t1 : tests
    if t1 in test_skip_native
      continue
    endif

    t1_src = t1 + '.c'
    t1_name = t1 + '-native'
    test_file_name_arg=['-DTEST_FILE_NAME="' + t1_name.replace('-', '_') + '.txt"']

    test(t1_name,
	 executable(t1_name, [t1_src] + test_extra_src.get(t1, []),
		    c_args: native_c_args + test_file_name_arg + ctype_c_args,
		    link_args: native_c_args,
                    dependencies: native_lib_m),
         suite: 'test-math',
         env: test_env
        )
  endforeach

  if enable_exhaustive_math_tests
    foreach f : functions
      test_name = 'test-math-compare-' + f + '-native'
      test_function_name_arg=['-DTEST_FUNC=' + f]

      test(test_name,
	   executable(test_name, 'test-math-compare.c',
		      c_args: native_c_args + test_function_name_arg + ctype_c_args,
		      link_args: native_c_args,
                      dependencies: native_lib_m),
           suite: 'test-math-compare',
           env: test_env,
           timeout: 7200,
          )
    endforeach
  endif

endif
