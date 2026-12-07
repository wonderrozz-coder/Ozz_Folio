// File name colors by type, age and name pattern, in the spirit of Total
// Commander's color filters. Rules live in ~/.config/omafile/colors.json.
//
// A rule matches when its mask matches the name, its kind matches the entry
// and its age limits match the modification time. Later rules win, so keep
// broad rules first and exceptions (ages, marked files) last.

var symbolicColors = { accent: true, urgent: true, muted: true, foreground: true };

function extensions(list) {
  var parts = [];
  for (var i = 0; i < list.length; i++) parts.push('*.' + list[i]);
  return parts.join(' ');
}

function defaultRules() {
  return [
    { label: 'Folders', kind: 'dir', match: '*', color: 'accent' },
    { label: 'Archives', color: '#a8a8a8',
      match: extensions(['zip', 'rar', 'arj', 'cab', 'h3m', 'tut', 'iso', '7z', 'tar', 'gz', 'tgz',
        'bz2', 'tbz2', 'xz', 'txz', 'zst', 'zstd', 'lz', 'lzma', 'lzo', 'cpio', 'rpm', 'deb',
        'apk', 'jar', 'war', 'ear', 'mpq', 'pak', 'pkg']) },
    { label: 'Source code', color: '#7fd4c1',
      match: extensions(['c', 'h', 'cc', 'cpp', 'cxx', 'hpp', 'hxx', 'cs', 'java', 'kt', 'kts', 'py',
        'pyw', 'js', 'mjs', 'cjs', 'ts', 'tsx', 'jsx', 'go', 'rs', 'rb', 'php', 'pl', 'pm', 'lua',
        'sh', 'bash', 'zsh', 'fish', 'ps1', 'psm1', 'sql', 'json', 'jsonc', 'yaml', 'yml', 'toml',
        'xml', 'css', 'scss', 'sass', 'less', 'qml', 'vue', 'svelte', 'astro', 'dart', 'r', 'mm',
        'swift', 'vim', 'el', 'lisp', 'clj', 'cljs', 'hs', 'erl', 'ex', 'exs', 'scala', 'groovy',
        'gradle', 'mk', 'cmake', 'nix']) },
    { label: 'Documents', color: '#b5affa',
      match: extensions(['rtf', 'sxw', 'htm', 'html', 'ini', 'doc', 'docx', 'txt', 'inf', 'wri', 'cfg',
        'log', 'md', 'markdown', 'pdf', 'odt', 'ods', 'odp', 'epub', 'mobi', 'azw3', 'djvu', 'chm',
        'tex', 'csv', 'tsv', 'xls', 'xlsx', 'xlsm', 'ppt', 'pptx', 'pps', 'ppsx', 'pages',
        'numbers', 'key']) },
    { label: 'Fonts', color: '#e6c07b',
      match: extensions(['ttf', 'otf', 'woff', 'woff2', 'eot', 'pfb', 'pfm']) },
    { label: 'Images', color: '#f76cdb',
      match: extensions(['jpg', 'jpeg', 'jpe', 'jfif', 'bmp', 'gif', 'png', 'tif', 'tiff', 'webp',
        'avif', 'heic', 'heif', 'jxl', 'ico', 'cur', 'raw', 'cr2', 'cr3', 'nef', 'arw', 'dng',
        'orf', 'rw2', 'raf', 'srw', 'pef', 'psd', 'xcf', 'exr', 'hdr']) },
    { label: 'Design and CAD', color: '#ffff91',
      match: extensions(['cdr', 'eps', 'cmx', 'ai', 'svg', 'afdesign', 'afphoto', 'afpub', 'sketch',
        'fig', 'indd', 'idml', 'qxd', 'qxp', 'dwg', 'dxf', 'dgn']) },
    { label: '3D models', color: '#ff8080',
      match: extensions(['max', 'obj', '3ds', 'blend', 'fbx', 'stl', 'dae', 'gltf', 'glb', 'usd',
        'usdz', 'abc', 'step', 'stp', 'iges', 'igs', '3dm', 'c4d', 'ma', 'mb', 'skp', 'lwo',
        'lws', 'x3d', 'ply', 'wrl', 'ztl', 'zpr']) },
    { label: 'Audio', color: '#6fff6f',
      match: extensions(['mp3', 'wav', 'wma', 'wv', 'flac', 'aac', 'm4a', 'ogg', 'oga', 'opus',
        'ape', 'alac', 'aiff', 'aif', 'mid', 'midi', 'mod', 'xm', 'it', 's3m']) },
    { label: 'Video', color: '#6fd7ff',
      match: extensions(['avi', 'mpg', 'mpeg', 'mp4', 'm4v', 'mkv', 'mov', 'wmv', 'asf', 'divx',
        '3gp', '3g2', 'ogv', 'webm', 'flv', 'f4v', 'mts', 'm2ts', 'vob', 'ts', 'bik']) },
    { label: 'Programs', color: '#ffff00',
      match: extensions(['exe', 'lnk', 'com', 'bat', 'cmd', 'msi', 'appimage', 'run', 'bin',
        'desktop']) },
    { label: 'Backups and working files', color: '#4b9696',
      match: '*.bak *.old *.orig *.backup *.tmp *.temp *.swp *.swo *.part *.crdownload *.download ' +
        '*.files *_files *.fil Backup_of_*.cdr *~' },
    { label: 'Marked with a plus', color: '#fdf59f', match: '+*' },
    { label: 'Changed in the last 24 hours', color: '#5f7590', kind: 'file', match: '*',
      newerThan: '1d' },
    { label: 'Changed in the last 20 minutes', color: '#2f7bd0', kind: 'file', match: '*',
      newerThan: '20m' },
    { label: 'Changed in the last 5 minutes', color: '#36a3ff', kind: 'file', match: '*',
      newerThan: '5m' }
  ];
}

function defaultConfig() {
  return {
    version: 1,
    enabled: true,
    adapt: true,
    help: 'match: space-separated glob masks, case does not matter. ' +
      'kind: any, file or dir. newerThan/olderThan: 30s, 5m, 2h, 1d. ' +
      'color: #rrggbb, a Total Commander BGR number, accent, urgent, muted or foreground. ' +
      'Later rules win.',
    rules: defaultRules()
  };
}

function parseConfig(text) {
  var raw = null;
  try {
    raw = JSON.parse(String(text || ''));
  } catch (e) {
    return { ok: false, error: 'colors.json is not valid JSON: ' + e.message };
  }
  if (!raw || typeof raw !== 'object' || Array.isArray(raw))
    return { ok: false, error: 'colors.json must contain a JSON object' };
  if (!Array.isArray(raw.rules))
    return { ok: false, error: 'colors.json needs a "rules" array' };

  var config = {};
  for (var key in raw) config[key] = raw[key];
  config.version = Number(config.version) || 1;
  config.enabled = config.enabled !== false;
  config.adapt = config.adapt !== false;
  config.rules = raw.rules;

  var usable = 0;
  for (var i = 0; i < raw.rules.length; i++) {
    if (compileRule(raw.rules[i])) usable++;
  }
  if (raw.rules.length > 0 && usable === 0)
    return { ok: false, error: 'colors.json has rules, but none of them are usable' };

  return { ok: true, config: config };
}

function parseKind(value) {
  var kind = String(value || 'any').toLowerCase();
  return kind === 'file' || kind === 'dir' || kind === 'link' ? kind : 'any';
}

function parseColor(value) {
  if (typeof value === 'number' && isFinite(value)) return tcColor(value);
  var text = String(value == null ? '' : value).trim();
  if (!text) return '';
  var lower = text.toLowerCase();
  if (symbolicColors[lower]) return lower;
  if (/^#[0-9a-f]{3}$/.test(lower)) {
    return '#' + lower.charAt(1) + lower.charAt(1) + lower.charAt(2) + lower.charAt(2) + lower.charAt(3) + lower.charAt(3);
  }
  if (/^#[0-9a-f]{6}$/.test(lower)) return lower;
  if (/^#[0-9a-f]{8}$/.test(lower)) return lower;
  if (/^\d+$/.test(lower)) return tcColor(Number(lower));
  return '';
}

// Total Commander stores colors as 0xBBGGRR.
function tcColor(value) {
  var n = Math.max(0, Math.min(16777215, Math.floor(Number(value) || 0)));
  var r = n & 255;
  var g = (n >> 8) & 255;
  var b = (n >> 16) & 255;
  return '#' + pad2hex(r) + pad2hex(g) + pad2hex(b);
}

function pad2hex(value) {
  var text = Number(value).toString(16);
  return text.length < 2 ? '0' + text : text;
}

function parseDuration(value) {
  if (value == null || value === '') return null;
  if (typeof value === 'number' && isFinite(value)) return Math.max(0, value * 60);
  var text = String(value).trim().toLowerCase();
  var pattern = /(\d+(?:\.\d+)?)\s*(s|m|h|d|w)?/g;
  var total = 0;
  var found = false;
  var match = null;
  while ((match = pattern.exec(text)) !== null) {
    if (!match[0]) break;
    found = true;
    var amount = Number(match[1]);
    var unit = match[2] || 'm';
    if (unit === 's') total += amount;
    else if (unit === 'h') total += amount * 3600;
    else if (unit === 'd') total += amount * 86400;
    else if (unit === 'w') total += amount * 604800;
    else total += amount * 60;
  }
  if (!found) return -1;
  return total;
}

function globSource(mask) {
  var source = String(mask || '');
  var out = '';
  for (var i = 0; i < source.length; i++) {
    var ch = source.charAt(i);
    if (ch === '*') out += '.*';
    else if (ch === '?') out += '.';
    else if (ch === '[') {
      var close = source.indexOf(']', i + 2);
      if (close < 0) {
        out += '\\[';
        continue;
      }
      var body = source.substring(i + 1, close);
      if (body.charAt(0) === '!') body = '^' + body.substring(1);
      else if (body.charAt(0) === '^') body = '\\^' + body.substring(1);
      out += '[' + body.replace(/\\/g, '\\\\') + ']';
      i = close;
    } else if ('\\^$.|+(){}'.indexOf(ch) >= 0) out += '\\' + ch;
    else out += ch;
  }
  return out;
}

function globToRegExp(mask) {
  return new RegExp('^' + globSource(mask) + '$', 'i');
}

function compileRule(rule) {
  if (!rule || typeof rule !== 'object') return null;
  var color = parseColor(rule.color);
  if (!color) return null;
  var masks = String(rule.match == null ? '*' : rule.match).trim().split(/\s+/);
  var clean = [];
  for (var i = 0; i < masks.length; i++) if (masks[i]) clean.push(masks[i]);
  if (clean.length === 0) clean.push('*');
  var newer = parseDuration(rule.newerThan);
  var older = parseDuration(rule.olderThan);
  if (newer === -1 || older === -1) return null;
  var parts = [];
  var suffixes = {};
  var wildcard = false;
  for (var j = 0; j < clean.length; j++) {
    var mask = clean[j];
    if (mask === '*') wildcard = true;
    else if (/^\*\.[^*?\[\]\\]+$/.test(mask)) suffixes[mask.substring(1).toLowerCase()] = true;
    else parts.push(globSource(mask));
  }
  return {
    label: String(rule.label || ''),
    masks: clean,
    suffixes: suffixes,
    hasSuffixes: Object.keys(suffixes).length > 0,
    regex: !wildcard && parts.length > 0 ? new RegExp('^(?:' + parts.join('|') + ')$', 'i') : null,
    wildcard: wildcard,
    color: color,
    kind: parseKind(rule.kind),
    newer: newer,
    older: older
  };
}

function compileRules(rules, globMatch) {
  var compiled = [];
  var hasTime = false;
  for (var i = 0; rules && i < rules.length; i++) {
    var rule = compileRule(rules[i]);
    if (!rule) continue;
    if (rule.newer != null || rule.older != null) hasTime = true;
    compiled.push(rule);
  }
  return { list: compiled, glob: globMatch, hasTime: hasTime };
}

function kindMatches(kind, entry) {
  if (kind === 'dir') return entry.isDir === true;
  if (kind === 'file') return entry.isDir !== true;
  if (kind === 'link') return entry.isLink === true;
  return true;
}

function masksMatch(rule, name, globMatch) {
  if (rule.wildcard) return true;
  if (rule.hasSuffixes) {
    var lower = name.toLowerCase();
    for (var dot = lower.indexOf('.'); dot >= 0; dot = lower.indexOf('.', dot + 1)) {
      if (rule.suffixes.hasOwnProperty(lower.slice(dot))) return true;
    }
  }
  return rule.regex ? rule.regex.test(name) : false;
}

function ageMatches(rule, mtime, now) {
  if (rule.newer == null && rule.older == null) return true;
  var modified = Number(mtime) || 0;
  if (modified <= 0) return false;
  var age = Number(now) - modified;
  if (rule.newer != null && age > rule.newer) return false;
  if (rule.older != null && age < rule.older) return false;
  return true;
}

// Returns the color of the last matching rule, or an empty string.
function match(rules, entry, nowSeconds) {
  if (!rules || !rules.list || !entry) return '';
  var name = String(entry.name || '');
  var color = '';
  for (var i = 0; i < rules.list.length; i++) {
    var rule = rules.list[i];
    if (!kindMatches(rule.kind, entry)) continue;
    if (!masksMatch(rule, name, rules.glob)) continue;
    if (!ageMatches(rule, entry.mtime, nowSeconds)) continue;
    color = rule.color;
  }
  return color;
}

function toHex(value) {
  if (typeof value === 'string') return value;
  if (!value || typeof value !== 'object') return '';
  var r = Math.round(Number(value.r) || 0);
  var g = Math.round(Number(value.g) || 0);
  var b = Math.round(Number(value.b) || 0);
  return '#' + pad2hex(r) + pad2hex(g) + pad2hex(b);
}

function parseHex(value) {
  var text = toHex(value).toLowerCase();
  if (/^#[0-9a-f]{3}$/.test(text)) {
    return {
      r: parseInt(text.charAt(1) + text.charAt(1), 16),
      g: parseInt(text.charAt(2) + text.charAt(2), 16),
      b: parseInt(text.charAt(3) + text.charAt(3), 16)
    };
  }
  if (/^#[0-9a-f]{6}$/.test(text)) {
    return {
      r: parseInt(text.substr(1, 2), 16),
      g: parseInt(text.substr(3, 2), 16),
      b: parseInt(text.substr(5, 2), 16)
    };
  }
  return null;
}

function channel(value) {
  var v = Math.max(0, Math.min(255, value)) / 255;
  return v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4);
}

function luminance(rgb) {
  return 0.2126 * channel(rgb.r) + 0.7152 * channel(rgb.g) + 0.0722 * channel(rgb.b);
}

function contrast(a, b) {
  var la = luminance(a);
  var lb = luminance(b);
  return la > lb ? (la + 0.05) / (lb + 0.05) : (lb + 0.05) / (la + 0.05);
}

function blend(from, to, amount) {
  return {
    r: from.r + (to.r - from.r) * amount,
    g: from.g + (to.g - from.g) * amount,
    b: from.b + (to.b - from.b) * amount
  };
}

var adaptCache = {};

// Keeps the color's hue but blends it toward the foreground until it is
// readable on the current background. A fixed Total Commander palette was
// made for one background, this one follows the theme.
function adaptColor(value, fg, bg) {
  var color = parseHex(value);
  if (!color) return String(value || '');
  var foreground = parseHex(fg);
  var background = parseHex(bg);
  if (!foreground || !background) return String(value || '');

  var key = toHex(color) + '|' + toHex(foreground) + '|' + toHex(background);
  if (adaptCache.hasOwnProperty(key)) return adaptCache[key];

  var result = toHex(color);
  for (var amount = 0.0; amount <= 1.0001; amount += 0.1) {
    var candidate = amount === 0 ? color : blend(color, foreground, amount);
    if (contrast(candidate, background) >= 3.2) {
      result = toHex(candidate);
      break;
    }
  }
  adaptCache[key] = result;
  return result;
}

function resolveColor(value, fg, bg, adapt) {
  var text = String(value == null ? '' : value);
  if (!text) return '';
  if (symbolicColors[text]) return text;
  if (adapt === false) return text;
  return adaptColor(text, fg, bg);
}

function configText(config) {
  return JSON.stringify(config, null, 2) + '\n';
}
