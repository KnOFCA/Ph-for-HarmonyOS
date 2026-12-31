import test from 'node:test'
import assert from 'node:assert/strict'
import { createHash } from 'node:crypto'
import { readFileSync } from 'node:fs'

test('DAL-W20 M1 signed HAP and twenty playback completions', () => {
  const evidence = JSON.parse(readFileSync('.sdd/m1-tablet/route-fix/device.json', 'utf8'))
  const hash = path => createHash('sha256').update(readFileSync(path)).digest('hex').toUpperCase()
  assert.equal(evidence.model, 'DAL-W20')
  assert.equal(evidence.api, 26)
  assert.equal(hash('src/entry/build/default/outputs/default/entry-default-signed.hap'), evidence.hap)
  for (const path of ['cpp/diagnostic.h', 'cpp/tablet.cpp', 'cpp/bridge.cpp', 'cpp/CMakeLists.txt',
    'ets/pages/Index.ets', 'ets/entryability/EntryAbility.ets', 'module.json5']) {
    assert.equal(hash('src/entry/src/main/' + path), evidence.sources[path], path)
  }
  assert.equal(evidence.ends.length, 20)
  evidence.ends.forEach((line, i) => {
    const route = i < 10 ? 'FAST' : 'NORMAL'
    const match = line.match(/^end (FAST|NORMAL) round=(\d+) frame=(\d+) last=144000 count=2 late=0 flash=6$/)
    assert.ok(match, line)
    assert.equal(match[1], route)
    assert.equal(Number(match[2]), i % 10 + 1)
    assert.ok(Number(match[3]) >= 145920)
  })
})
