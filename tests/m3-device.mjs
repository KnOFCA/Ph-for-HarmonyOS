import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { createHash } from 'node:crypto'

const run = JSON.parse(readFileSync('.sdd/m3-song/device.json', 'utf8'))
const hash = file => createHash('sha256').update(readFileSync(file)).digest('hex').toUpperCase()
assert.equal(run.model, 'DAL-W20')
assert.equal(run.api, 26)
assert.equal(run.hap, hash('src/entry/build/default/outputs/default/entry-default-signed.hap'))
for (const file of ['orbit.h', 'stage.h', 'practice.h', 'tablet.cpp', '../ets/pages/Index.ets']) {
  assert.equal(run.sources[file], hash('src/entry/src/main/cpp/' + file))
}
assert.equal(run.probe, '第 5 拍 · 3000 ms')
assert.equal(run.ends.length, 4)
assert.equal(run.screens.length, 4)
for (const [i, line] of run.ends.entries()) {
  const count = i < 2 ? 90 : 198
  const mode = i % 2 ? 22 : 21
  const match = /^finish mode=(\d+) score=1000000 p=(\d+) g=0 miss=0 late=0 frame=(\d+)$/.exec(line)
  assert.ok(match, line)
  assert.equal(Number(match[1]), mode)
  assert.equal(Number(match[2]), count)
  assert.ok(Number(match[3]) >= 78 * 48000 + 1920)
  const text = '结算  ' + (mode === 21 ? '自动' : '回放') + '  FAST  1000000 分  最大连击 ' +
    count + '  P ' + count + '  G 0  Miss 0  早 0  晚 0' + (mode === 22 ? '  逐音一致' : '')
  assert.equal(run.screens[i], text)
}
console.log(run.model, run.system, run.screens)
