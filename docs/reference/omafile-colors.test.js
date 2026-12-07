'use strict';

var test = require('node:test');
var assert = require('node:assert/strict');
var loadModule = require('./load.js');

var Colors = loadModule('Colors.js');
var Model = loadModule('Model.js');

function compile(rules) {
  return Colors.compileRules(rules, Model.globMatch);
}

function file(name, extra) {
  var entry = { name: name, isDir: false, isLink: false, mtime: 1000000 };
  for (var key in extra || {}) entry[key] = extra[key];
  return entry;
}

function folder(name) {
  return { name: name, isDir: true, isLink: false, mtime: 1000000 };
}

test('masks are space separated, case insensitive globs', function () {
  var rules = compile([{ match: '*.JPG *.jpeg', color: '#111111' }]);
  assert.equal(Colors.match(rules, file('photo.jpg'), 1000000), '#111111');
  assert.equal(Colors.match(rules, file('photo.JPEG'), 1000000), '#111111');
  assert.equal(Colors.match(rules, file('photo.png'), 1000000), '');
});

test('a plus prefix is a literal glob, like Total Commander', function () {
  var rules = compile([{ match: '+*', color: '#222222' }]);
  assert.equal(Colors.match(rules, file('+keep'), 1000000), '#222222');
  assert.equal(Colors.match(rules, file('keep'), 1000000), '');
});

test('kind limits a rule to files, folders or links', function () {
  var rules = compile([
    { match: '*', kind: 'dir', color: '#333333' },
    { match: '*', kind: 'file', color: '#444444' }
  ]);
  assert.equal(Colors.match(rules, folder('src'), 1000000), '#333333');
  assert.equal(Colors.match(rules, file('src'), 1000000), '#444444');
  assert.equal(Colors.match(rules, { name: 'src', isDir: false, isLink: true, mtime: 1000000 }, 1000000), '#444444');
});

test('the last matching rule wins', function () {
  var rules = compile([
    { match: '*.cdr', color: '#555555' },
    { match: 'Backup_of_*.cdr', color: '#666666' }
  ]);
  assert.equal(Colors.match(rules, file('drawing.cdr'), 1000000), '#555555');
  assert.equal(Colors.match(rules, file('Backup_of_drawing.cdr'), 1000000), '#666666');
});

test('newerThan and olderThan use modification time', function () {
  var now = 1000000;
  var rules = compile([{ match: '*', newerThan: '5m', color: '#777777' }]);
  assert.equal(Colors.match(rules, file('new', { mtime: now - 60 }), now), '#777777');
  assert.equal(Colors.match(rules, file('old', { mtime: now - 301 }), now), '');
  assert.equal(Colors.match(rules, file('unknown', { mtime: 0 }), now), '');

  rules = compile([{ match: '*', olderThan: '1d', color: '#888888' }]);
  assert.equal(Colors.match(rules, file('old', { mtime: now - 90000 }), now), '#888888');
  assert.equal(Colors.match(rules, file('new', { mtime: now - 60 }), now), '');
});

test('durations accept units and compounds', function () {
  var rules = compile([{ match: '*', newerThan: '1h30m', color: '#999999' }]);
  assert.equal(Colors.match(rules, file('a', { mtime: 1000000 - 60 * 60 }), 1000000), '#999999');
  assert.equal(Colors.match(rules, file('a', { mtime: 1000000 - 91 * 60 }), 1000000), '');
});

test('a broken duration is not an unconditional rule', function () {
  var rules = compile([{ match: '*', newerThan: 'soon', color: '#aaaaaa' }]);
  assert.equal(rules.list.length, 0);
  assert.equal(Colors.match(rules, file('a'), 1000000), '');
});

test('Total Commander colors are BGR numbers', function () {
  assert.equal(Colors.parseColor(7339887), '#6fff6f');
  assert.equal(Colors.parseColor(262145), '#010004');
  assert.equal(Colors.parseColor('65535'), '#ffff00');
  assert.equal(Colors.parseColor('#abc'), '#aabbcc');
  assert.equal(Colors.parseColor('#A1B2C3'), '#a1b2c3');
  assert.equal(Colors.parseColor('accent'), 'accent');
  assert.equal(Colors.parseColor('nonsense'), '');
});

test('parseConfig rejects broken files and keeps good ones', function () {
  var broken = Colors.parseConfig('{');
  assert.equal(broken.ok, false);
  assert.match(broken.error, /valid JSON/);

  var missing = Colors.parseConfig('{"enabled": true}');
  assert.equal(missing.ok, false);
  assert.match(missing.error, /rules/);

  var empty = Colors.parseConfig('{"rules": []}');
  assert.equal(empty.ok, true);
  assert.equal(empty.config.enabled, true);

  var unusable = Colors.parseConfig('{"rules": [{"match": "*"}]}');
  assert.equal(unusable.ok, false);

  var good = Colors.parseConfig('{"enabled": false, "adapt": false, "rules": [{"match": "*.jpg", "color": 7339887}]}');
  assert.equal(good.ok, true);
  assert.equal(good.config.enabled, false);
  assert.equal(good.config.adapt, false);
});

test('default rules cover the Total Commander types and more', function () {
  var rules = compile(Colors.defaultConfig().rules);
  var old = 1000000 - 2 * 86400;
  function color(name) { return Colors.match(rules, file(name, { mtime: old }), 1000000); }

  assert.equal(color('drawing.cdr'), '#ffff91');
  assert.equal(color('model.obj'), '#ff8080');
  assert.equal(color('photo.jpg'), '#f76cdb');
  assert.equal(color('track.mp3'), '#6fff6f');
  assert.equal(color('movie.mkv'), '#6fd7ff');
  assert.equal(color('backup.zip'), '#a8a8a8');
  assert.equal(color('program.exe'), '#ffff00');
  assert.equal(color('program.AppImage'), '#ffff00');
  assert.equal(color('notes.md'), '#b5affa');
  assert.equal(color('main.cpp'), '#7fd4c1');
  assert.equal(color('Backup_of_drawing.cdr'), '#4b9696');
  assert.equal(color('+keep'), '#fdf59f');
  assert.equal(color('plain'), '');
});

test('default folders use the theme accent', function () {
  var rules = compile(Colors.defaultConfig().rules);
  assert.equal(Colors.match(rules, folder('src'), 1000000), 'accent');
});

test('default age rules layer from a day to five minutes', function () {
  var rules = compile(Colors.defaultConfig().rules);
  var now = 1000000;
  assert.equal(Colors.match(rules, file('a.txt', { mtime: now - 60 }), now), '#36a3ff');
  assert.equal(Colors.match(rules, file('a.txt', { mtime: now - 600 }), now), '#2f7bd0');
  assert.equal(Colors.match(rules, file('a.txt', { mtime: now - 3600 }), now), '#5f7590');
  assert.equal(Colors.match(rules, file('a.txt', { mtime: now - 2 * 86400 }), now), '#b5affa');
});

test('adaptation keeps colors readable without touching symbolic ones', function () {
  var dark = Colors.adaptColor('#010004', '#e0e0e0', '#1a1a1a');
  assert.notEqual(dark, '#010004');

  var light = Colors.adaptColor('#ffff00', '#1a1a1a', '#ffffff');
  assert.notEqual(light, '#ffff00');

  assert.equal(Colors.resolveColor('accent', '#e0e0e0', '#1a1a1a', true), 'accent');
  assert.equal(Colors.resolveColor('#f76cdb', '#e0e0e0', '#1a1a1a', false), '#f76cdb');
});

test('a readable color is left alone on both themes', function () {
  assert.equal(Colors.adaptColor('#f76cdb', '#e0e0e0', '#1a1a1a'), '#f76cdb');
  assert.equal(Colors.adaptColor('#1a5fb4', '#1a1a1a', '#ffffff'), '#1a5fb4');
});

test('compiled masks agree with the model glob matcher', function () {
  var patterns = ['*.jpg', '*.tar.gz', 'file?.txt', '[a-c]*.log', '*[0-9].tmp',
    '[!a]*.cfg', '*.[ch]', 'foo*bar*', '*~', '*.JPG'];
  var names = ['photo.jpg', 'PHOTO.JPG', 'archive.tar.gz', 'file1.txt', 'file12.txt',
    'bravo.log', 'zulu.log', 'run1.tmp', 'run1.tmp.bak', 'boot.cfg', 'root.cfg',
    'main.c', 'main.h', 'main.o', 'foo-bar-baz', 'foo-bar', 'draft~', 'plain'];
  for (var p = 0; p < patterns.length; p++) {
    var rules = compile([{ label: patterns[p], match: patterns[p], kind: 'file', color: '#ffffff' }]);
    for (var n = 0; n < names.length; n++) {
      var expected = Model.globMatch(patterns[p], names[n]) ? '#ffffff' : '';
      assert.equal(Colors.match(rules, file(names[n], { mtime: 100 }), 1000000), expected,
        patterns[p] + ' vs ' + names[n]);
    }
  }
});

