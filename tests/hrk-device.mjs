import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { createHash } from 'node:crypto'
import { execFileSync } from 'node:child_process'

const run = JSON.parse(readFileSync('.sdd/hrk-runtime/device.json', 'utf8'))
const hash = path => createHash('sha256').update(readFileSync(path)).digest('hex')
assert.equal(run.model, 'DAL-W20')
assert.equal(run.api, 26)
assert.equal(run.probe, '第 5 拍 · 3000 ms')
assert.equal(run.kernel, execFileSync('git', ['-C', 'external/kernel', 'rev-parse', 'HEAD'], { encoding: 'utf8' }).trim())
assert.equal(run.hap, hash('src/entry/build/default/outputs/default/entry-default-signed.hap'))
for (const name of ['runtime.h', 'rules.h', 'practice.h', 'diagnostic.h', 'tablet.cpp', 'library.h', 'orbit.h', 'stage.h'])
  assert.ok(run.sources['src/entry/src/main/cpp/' + name], name)
for (const [file, digest] of Object.entries(run.sources)) assert.equal(hash(file), digest, file)

const events = run.events.map(([, event]) => event)
const finishes = events.filter(event => event.startsWith('finish mode='))
const screens = run.suite.map(([, status]) => status).join('\n')
function resumed(at, additional = []) {
  assert.ok(at >= 0)
  const pause = /^暂停 frame=([1-9]\d*) audio=0 contacts=0 pending=0$/.exec(events[at])
  assert.ok(pause, events[at])
  assert.deepEqual(events.slice(at + 1, at + 4 + additional.length), [...additional, 'resume frame=' + pause[1], 'start base=' + pause[1], 'progress'])
}
function finish(i, prefix, frames) {
  const [summary, frame] = finishes[i].split(' frame=')
  assert.equal(summary, prefix)
  assert.ok(Number(frame) >= frames + 1920)
}
switch (process.argv[2]) {
  case 'cold': {
    const cold = JSON.parse(readFileSync('.sdd/hrk-runtime/cold.json', 'utf8'))
    assert.deepEqual(cold.map(row => row.status), [run.probe, '时间轴校验失败', '时间轴调用失败', run.probe])
    assert.equal(new Set(cold.map(row => row.hap)).size, 3)
    assert.equal(cold[0].hap, run.hap)
    assert.deepEqual(cold[0], cold.at(-1))
    assert.deepEqual([cold[0].best, cold[0].offset], run.live[0].slice(1))
    break
  }
  case 'live': {
    const i = events.indexOf('pause pending=2 remaining=0 inputs=2')
    assert.ok(i >= 0)
    assert.equal(run.events[i][0], run.events[i - 1][0])
    resumed(i - 1, [events[i]])
    const [start, paused, playing, result, replay, returned] = run.live
    assert.deepEqual(start, returned)
    assert.match(paused[1], /^暂停 +手打 +FAST +\d+ \/ 30 s +连击 1 +P -?\d+ ms$/)
    assert.match(playing[1], /^播放 +手打/)
    assert.match(result[1], /^结算 +手打 +FAST +14705 分 +最大连击 1 +P 1 +G 0 +Miss 67 +早 1 +晚 0 +未提高$/)
    assert.equal(replay[1], result[1].replace('手打', '回放').replace('未提高', '  逐音一致'))
    for (const [j, mode] of [20, 22].entries())
      finish(j, 'finish mode=' + mode + ' score=14705 p=1 g=0 miss=67 late=0', 1440000)
    break
  }
  case 'audio': {
    const route = events.indexOf('simulate route')
    assert.ok(route > 0)
    const ends = events.slice(0, route).filter(event => event.startsWith('end '))
    assert.equal(ends.length, 20)
    for (const [i, line] of ends.entries()) {
      const match = /^end (FAST|NORMAL) round=(\d+) frame=(\d+) last=144000 count=2 late=0 flash=6$/.exec(line)
      assert.ok(match, line)
      assert.equal(match[1], i < 10 ? 'FAST' : 'NORMAL')
      assert.equal(Number(match[2]), i % 10 + 1)
      assert.ok(Number(match[3]) >= 145920)
    }
    resumed(events.findIndex((e, i) => i > route && e.startsWith('暂停 frame=')))
    assert.match(screens, /播放 +画面 0 ms/)
    assert.match(screens, /播放 +0\/20/)
    break
  }
  case 'songs': {
    assert.equal(finishes.length, 8)
    assert.match(screens, /暂停 +自动/)
    const routePause = events.findIndex((e, i) => i > events.indexOf('simulate route') && e.startsWith('暂停 frame='))
    resumed(events.findIndex((e, i) => i > routePause && e.startsWith('暂停 frame=')))
    for (const [i, [song, count]] of [['Tap 30', 68], ['双轨 · 普通', 90], ['双轨 · 进阶', 198]].entries()) {
      const rows = run.suite.filter(([name]) => name === song)
      const best = rows.filter(([, x]) => x.startsWith('最佳成绩'))
      assert.ok(best.length >= 2)
      assert.deepEqual(best[0], best.at(-1))
      for (const [j, mode] of ['自动', '回放'].entries()) {
        const title = '结算 ' + mode + ' FAST 1000000 分 最大连击 ' + count + ' P ' + count + ' G 0 Miss 0 早 0 晚 0'
        assert.ok(rows.some(([, x]) => x.replace(/ +/g, ' ') === title + (j ? ' 逐音一致' : '')), song + mode)
        finish(2 + i * 2 + j, 'finish mode=' + (21 + j) + ' score=1000000 p=' + count + ' g=0 miss=0 late=0', (i ? 78 : 30) * 48000)
      }
    }
    break
  }
  default: assert.fail('expected cold, live, audio or songs')
}
console.log(run.model, process.argv[2], 'PASS')
