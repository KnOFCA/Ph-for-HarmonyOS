import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { createHash } from 'node:crypto'

const dir = '.sdd/m1-tablet/'
const read = path => readFileSync(dir + path, 'utf8').replaceAll('\r\n', '\n')
const json = path => JSON.parse(read(path))
const hash = path => createHash('sha256').update(read(path)).digest('hex')

test('M1 review links the original FAST failure to the reviewed 22 checks', () => {
  assert.equal(hash('review.json'), 'd070bea1a16c315f56cbb3a9ccda0b38cc713ee7d258794248731b929dfc7e25')
  const review = json('review.json')
  assert.equal(review.reviewer, '/root/m1_reviewer')
  assert.equal(review.state, 'PASS')
  assert.equal(review.run, '1798699631887-fb564e4b-fcb7-43f0-8135-07d6484ec8ce.json')
  const report = json('runs/' + review.run)
  assert.equal(report.source, 'ba9b8aba46974e1cfc575004a706baf9ae90ecc991bb8e03a98330eb2de454dd')
  assert.equal(review.source, report.source)
  assert.equal(report.changed, false)
  assert.equal(report.state, 'PASS')
  assert.equal(report.results.length, 22)
  assert.ok(report.results.every(r => r.state === 'PASS' && r.code === 0))
  assert.deepEqual(json('task.json').checks.slice(0, 22), report.task.checks)

  const original = json('runs/' + review.failure)
  assert.equal(original.state, 'FAIL')
  assert.equal(original.source, 'ef99e6f1405faeeb43acaa2fa356ccc7a7e5288adcaf57b9baf052fba58a7e45')
  assert.deepEqual(original.task, json('route-fix/task-before.json'))
  const failed = original.results.filter(r => r.state !== 'PASS')
  assert.equal(failed.length, 1)
  assert.match(failed[0].expect, /FAST.*外放/)
  const old = json('manual-20261231.json')
  const fixed = json('route-fix/manual.json')
  assert.equal(old.route.result, 'FAIL')
  assert.notEqual(old.hap, fixed.hap)
  assert.equal(fixed.hap, review.hap)
  for (const item of [fixed.route, fixed.normalRoute]) {
    assert.equal(item.result, 'PASS')
    const events = item.events.map(line => line.slice(13))
    const stop = events.indexOf('output stop type=2 notified=0')
    assert.ok(stop > 0)
    assert.match(events[stop + 1], /^暂停 frame=\d+ audio=0 contacts=0/)
    assert.ok(events.slice(stop + 2).some(line => line.startsWith('end ' + item.mode + ' ')))
  }
  for (const id of ['T1', 'T2', 'T6-M1', 'P0']) {
    assert.equal(review.decisions[id].state, 'PASS')
    assert.ok(review.decisions[id].reason.trim())
  }
  assert.ok(review.limits.some(line => line.includes('轮间')))
  for (const path of ['runs/' + review.run, 'runs/' + review.failure, 'manual-20261231.json',
    'route-fix/device.json', 'route-fix/manual.json', 'route-fix/probes.json']) {
    assert.equal(hash(path), review.hashes[path], path)
  }
})
