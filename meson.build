project(
  'alaska',
  'cpp',
  version: '1.0.0',
  license: 'Unlicense',
  meson_version: '>=0.56',
  default_options: [
    'cpp_std=c++17',
    'warning_level=2',
    'prefix=/usr',
  ],
)

gtkmm = dependency('gtkmm-3.0')

conf = configuration_data()
conf.set_quoted('VERSION', meson.project_version())
conf.set_quoted('APP_ID', 'org.gmgauthier.Alaska')
conf.set_quoted('DATADIR', get_option('prefix') / get_option('datadir') / 'alaska')
conf.set_quoted('SOURCE_ROOT', meson.project_source_root())

configure_file(
  output: 'config.hpp',
  configuration: conf,
)

inc = include_directories('.', 'src')

executable(
  'alaska',
  'src/main.cpp',
  'src/application.cpp',
  'src/paths.cpp',
  'src/main_window.cpp',
  'src/table.cpp',
  'src/layout.cpp',
  'src/game.cpp',
  'src/about_dialog.cpp',
  'src/rules_dialog.cpp',
  'src/options_dialog.cpp',
  'src/deck_dialog.cpp',
  'src/backs.cpp',
  'src/settings.cpp',
  include_directories: inc,
  dependencies: [gtkmm],
  install: true,
  install_dir: get_option('bindir'),
)

m0_layout = executable(
  'alaska-m0-layout',
  'tests/test_m0_layout.cpp',
  'src/layout.cpp',
  include_directories: inc,
)
test('m0-layout', m0_layout)

m1_play = executable(
  'alaska-m1-play',
  'tests/test_m1_play.cpp',
  'src/game.cpp',
  include_directories: inc,
)
test('m1-play', m1_play)

m2_score = executable(
  'alaska-m2-score',
  'tests/test_m2_score.cpp',
  'src/game.cpp',
  include_directories: inc,
)
test('m2-score', m2_score)

m2_settings = executable(
  'alaska-m2-settings',
  'tests/test_m2_settings.cpp',
  'src/settings.cpp',
  'src/game.cpp',
  include_directories: inc,
  dependencies: [dependency('glibmm-2.4')],
)
test('m2-settings', m2_settings)

m3_finish = executable(
  'alaska-m3-finish',
  'tests/test_m3_finish.cpp',
  'src/game.cpp',
  'src/settings.cpp',
  include_directories: inc,
  dependencies: [dependency('glibmm-2.4')],
)
test('m3-finish', m3_finish)

m3_options = executable(
  'alaska-m3-options',
  'tests/test_m3_options.cpp',
  'src/game.cpp',
  include_directories: inc,
)
test('m3-options', m3_options)

m4_tree = executable(
  'alaska-m4-tree',
  'tests/test_m4_tree.cpp',
  include_directories: inc,
)
test('m4-tree', m4_tree)

install_data(
  'data/alaska.desktop',
  install_dir: get_option('datadir') / 'applications',
)

install_data(
  'data/skin/lcos/lcos.css',
  install_dir: get_option('datadir') / 'alaska' / 'skin' / 'lcos',
)

install_data(
  'brand/backs/lcos.png',
  install_dir: get_option('datadir') / 'alaska' / 'backs',
)

install_data(
  'brand/icon.svg',
  rename: 'alaska.svg',
  install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps',
)
