import assert from 'node:assert/strict'
import { createHash } from 'node:crypto'
import { readFileSync } from 'node:fs'

const device = JSON.parse(readFileSync('.sdd/m4-library/device.json', 'utf8'))
const { initial, current } = device
const hap = readFileSync('src/entry/build/default/outputs/default/entry-default-signed.hap')
assert.equal(createHash('sha256').update(hap).digest('hex').toUpperCase(), current.sha256)
assert.equal(device.model, 'DAL-W20')
assert.equal(device.api, 26)
assert.deepEqual(initial.saved, [21, -14])
assert.deepEqual(initial.afterForceStop, initial.saved)
assert.deepEqual(device.firstAuto.initialOffsets, [0, 0])
assert.equal(device.firstAuto.sha256, 'D7751589352AF2FEB96148B72934F6A1CE9E9265AA338DEDE8AA04656BA5AD46')
assert.deepEqual(device.feedback.reportedMs, [-70, -42])
assert.deepEqual(current.initialOffsets, [-42, 0])
assert.deepEqual(current.afterRestart, current.initialOffsets)
assert.equal(device.feedback.best, 982352)
assert.deepEqual(current.calibration, ['播放  画面 0 ms', '播放  0/20'])
function checkAuto(current, best) {
  assert.equal(current.probeMs, 3000)
  assert.deepEqual(current.choices, ['Tap 30', '双轨 · 进阶', '双轨 · 普通', 'Tap 30'])
  const a = current.auto
  assert.equal(a.pausedContacts, 0)
  assert.equal(a.pausedAudio, 0)
  assert.ok(a.pausedFrame > 0 && a.pausedFrame < 30 * 48000)
  assert.deepEqual(a.foregroundSeconds, Array(2).fill(Math.floor(a.pausedFrame / 48000)))
  assert.equal(a.confirmFrame, a.pausedFrame)
  assert.equal(a.startBase, a.pausedFrame)
  assert.ok(a.finishFrame >= 30 * 48000 + 1920)
  assert.match(a.result, /^结算 +自动 +FAST +1000000 分 +最大连击 68 +P 68 +G 0 +Miss 0 +早 0 +晚 0$/)
  assert.deepEqual([a.bestBefore, a.bestReturned, a.bestAfterForceStop], [best, best, best])
}
checkAuto(device.firstAuto, '—')
checkAuto(current, device.feedback.best)
