// npm install --prefix .build/icons @resvg/resvg-js@2.6.2
const {Resvg} = require('../.build/icons/node_modules/@resvg/resvg-js')
const fs = require('node:fs')
const svg = fs.readFileSync('packaging/Eargasm.svg')
function raster(value) {
  return new Resvg(svg, {fitTo:{mode:'width',value}}).render().asPng()
}
fs.writeFileSync('packaging/Eargasm.png', raster(1024))
fs.writeFileSync('assets/eargasm.png', raster(256))
const sizes = [16,24,32,48,64,128,256]
const header = Buffer.alloc(6+16*sizes.length)
header.writeUInt16LE(1,2)
header.writeUInt16LE(sizes.length,4)
let offset = header.length
const images = sizes.map((size,i)=>{
  const png = raster(size)
  const pos = 6+16*i
  header[pos]=header[pos+1]=size%256
  header.writeUInt16LE(1,pos+4)
  header.writeUInt16LE(32,pos+6)
  header.writeUInt32LE(png.length,pos+8)
  header.writeUInt32LE(offset,pos+12)
  offset += png.length
  return png
})
fs.writeFileSync('packaging/Eargasm.ico',Buffer.concat([header,...images]))
