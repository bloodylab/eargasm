// Build the old release's resource inventory into its own updater. Never
// infer ownership from a file of the same name in the incoming release.
const fs = require('node:fs')
const path = require('node:path')
const { createHash } = require('node:crypto')
const root = process.argv[2]
const inventory = Object.create(null)
function visit(name) {
  const file = path.join(root, name)
  const stat = fs.lstatSync(file)
  if (stat.isDirectory()) {
    for (const child of fs.readdirSync(file).sort()) visit(name ? name + '/' + child : child)
  } else if (!stat.isFile()) {
    throw Error('Unsupported resource ' + name)
  } else if (!['Eargasm.exe', 'eargasm', 'Contents/MacOS/Eargasm', 'Contents/Info.plist',
    'eargasm-update', 'eargasm-update.exe', 'Contents/MacOS/eargasm-update'].includes(name)) {
    inventory[name] = createHash('sha256').update(fs.readFileSync(file)).digest('hex')
  }
}
visit('')
if (!Object.keys(inventory).some(name => name.endsWith('assets/body.ttf'))) throw Error('Missing resources')
console.log(Buffer.from(JSON.stringify(inventory)).toString('base64'))
