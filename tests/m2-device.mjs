import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {createHash} from 'node:crypto'

const run = JSON.parse(readFileSync('.sdd/m2-tap/device-fixed.json', 'utf8'))
const hap = readFileSync('src/entry/build/default/outputs/default/entry-default-signed.hap')
assert.equal(run.model, 'DAL-W20')
assert.equal(run.hap, createHash('sha256').update(hap).digest('hex').toUpperCase())
assert.equal(run.ends.length, 2)
for (const [index, line] of run.ends.entries()) {
  const match = /^finish mode=(21|22) score=1000000 p=68 g=0 miss=0 late=0 frame=(\d+)$/.exec(line)
  assert.ok(match, line)
  assert.equal(Number(match[1]), 21 + index)
  assert.ok(Number(match[2]) >= 1441920)
}
assert.match(run.auto, /^结算 +自动 +(FAST|NORMAL) +1000000 分 +最大连击 68 +P 68 +G 0 +Miss 0 +早 0 +晚 0$/)
assert.equal(run.replay, run.auto.replace('自动', '回放') + '  逐音一致')
console.log(run.model, run.auto, run.replay)
