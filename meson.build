project(
    'libdectalk',
    'cpp',
    default_options: [
        'cpp_std=c++23',
        'warning_level=3',
        'werror=true',
    ],
    version: '1.0',
    license: 'GPL-2.0-only',
    meson_version: '>= 1.1',
    license_files: ['LICENSE', 'NOTICE'],
)

if build_machine.subsystem() == 'macos'
    include_install_dir = 'include'
    shared_lib_dir = 'lib'
    pkg_config_install_dir = shared_lib_dir + '/pkgconfig'
else
    include_install_dir = '/usr/include'
    shared_lib_dir = '/usr/lib'
    pkg_config_install_dir = '/usr/share/pkgconfig'
endif

pkg_fn = import('pkgconfig')

##########################################
####### Core library source files ########
##########################################
dectalk_sources = [
    'src/dectalk.cpp',
    'src/frame.cpp',
    'src/speechPlayer.cpp',
    'src/speechWaveGenerator.cpp',
    'src/phoneme_data.cpp',
    'src/ipa_processor.cpp',
    'src/audio_output.cpp',
]

dectalk_include_dirs = include_directories(
    'include',
    'src',
    'vendor',
)

##########################################
########### Platform link args ###########
##########################################
link_args = []
if build_machine.subsystem() == 'macos'
    link_args += ['-framework', 'CoreAudio', '-framework', 'AudioToolbox']
endif

##########################################
########## Build the library #############
##########################################
dectalk_lib = shared_library(
    'dectalk',
    dectalk_sources,
    include_directories: dectalk_include_dirs,
    link_args: link_args,
    install: true,
    install_dir: shared_lib_dir,
)

##########################################
######### Build examples #################
##########################################
executable(
    'say_hannah',
    'examples/say_hannah.cpp',
    include_directories: dectalk_include_dirs,
    link_with: dectalk_lib,
    link_args: link_args,
)

executable(
    'say_helloworld',
    'examples/say_helloworld.cpp',
    include_directories: dectalk_include_dirs,
    link_with: dectalk_lib,
    link_args: link_args,
)

##########################################
########### Pkg-config ###################
##########################################
pkg_fn.generate(
    dectalk_lib,
    description: 'Klatt-based speech synthesizer library (ported from NV Speech Player)',
    install_dir: pkg_config_install_dir,
)

##########################################
########### Install headers ##############
##########################################
install_subdir('include/dectalk', install_dir: include_install_dir)

##########################################
############ Doxygen target ##############
##########################################
doxygen = find_program('doxygen', required: false)
if doxygen.found()
    doxyfile = configure_file(
        input: 'docs/Doxyfile.in',
        output: 'Doxyfile',
        configuration: {
            'SOURCE_DIR': meson.project_source_root(),
            'OUTPUT_DIR': meson.project_build_root() + '/docs',
            'PROJECT_NAME': meson.project_name(),
            'PROJECT_VERSION': meson.project_version(),
        },
    )
    run_target(
        'docs',
        command: [doxygen, doxyfile],
    )
endif

##########################################
############# Lint target ################
##########################################
clangtidy = find_program('clang-tidy', required: false)
if clangtidy.found()
    checks = '-clang-diagnostic-*,modernize-*,cppcoreguidelines-*,-readability-*'
    run_target(
        'lint',
        command: [
            clangtidy,
            '-p', meson.project_build_root(),
            '-checks=' + checks,
            '-warnings-as-errors=*',
        ] + dectalk_sources,
    )
endif
