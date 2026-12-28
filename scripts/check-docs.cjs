// Keep the release overview and the original gallery images usable offline.
const assert = require('node:assert/strict')
const fs = require('node:fs')
const path = require('node:path')
process.chdir(path.join(__dirname, '..'))

const read = file => fs.readFileSync(file, 'utf8')
const files = ['.', 'docs', 'docs/releases', 'perf'].flatMap(dir =>
  fs.readdirSync(dir).filter(name => name.endsWith('.md')).map(name => path.join(dir, name)))
const images = new Set()
for (const file of files) {
  const links = read(file).matchAll(/(?:\]\(|(?:href|src)=")([^")\s]+)/g)
  for (const [, ref] of links) {
    if (/^https?:\/\//.test(ref)) continue
    const [name, id] = ref.split('#')
    const target = name ? path.join(path.dirname(file), name) : file
    assert.ok(fs.existsSync(target), file + ' links to missing ' + target)
    if (target.endsWith('.png')) images.add(target)
    if (id) {
      const content = read(target)
      const headings = [...content.matchAll(/^#+ (.+)$/gm)].map(([, title]) =>
        title.toLowerCase().replace(/[^\w -]/g, '').trim().replace(/ /g, '-'))
      assert.ok(content.includes('id="' + id + '"') || headings.includes(id), file + ' links to missing ' + ref)
    }
  }
}
for (const image of images) {
  const data = fs.readFileSync(image)
  assert.equal(data.subarray(0, 8).toString('hex'), '89504e470d0a1a0a', image)
  assert.ok(data.readUInt32BE(16) > 0 && data.readUInt32BE(20) > 0, image)
}

const overview = read('README.md')
const pkg = read('package.blood')
const models = read('src/verify/proofs.txt').trim().split(/\r?\n/)
const proofs = models.reduce((sum, row) => sum + Number(row.split(/\s+/)[1]), 0)
for (const [field, label] of [['version', 'release'], ['toolchain', 'Blood']]) {
  const version = pkg.match(new RegExp(field + ': "([^"]+)"'))[1]
  assert.ok(overview.includes('/badge/' + label + '-' + version + '-'), 'Stale ' + label + ' badge')
}
assert.ok(overview.includes('/badge/Z3-' + proofs + '%20proofs-'), 'Stale proof badge')
assert.ok(overview.includes(proofs + ' properties across ' + models.length + ' Z3 models'), 'Stale verification summary')
console.log('Checked', files.length, 'documents and', images.size, 'linked PNGs')
assert.ok(overview.includes('gh repo clone bloodylab/eargasm\ncd eargasm\n'), 'Check repository casing')
assert.ok(overview.includes('Eargasm-macos-arm64.dmg') && overview.includes('Install in PATH'), 'Missing installation instructions')
