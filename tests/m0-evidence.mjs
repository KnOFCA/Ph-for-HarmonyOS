import test from 'node:test'
import assert from 'node:assert/strict'
import { execFileSync } from 'node:child_process'
import { createHash } from 'node:crypto'
import { readFileSync } from 'node:fs'

test('DAL-W20 archived T0 observations and restored artifact', () => {
  const baseline = 'ab519b936481fc0744b510933beeedd92a185c49'
  const evidence = readFileSync('VALIDATION.md', 'utf8')
    .split('## SYS-RHYTHM · DAL-W20 单平板 T0 复测')[1].split('\n## ')[0]
  const rows = [...evidence.matchAll(/^\| ([^|]+) \| ([^|]+) \| ([A-F0-9]{64}) \|/gm)]
  const normal = '第 5 拍 · 3000 ms'
  assert.deepEqual(rows.map(row => row[2]), [normal, '时间轴校验失败', '时间轴调用失败', normal])
  assert.match(rows[1][1], /2999\.0/)
  assert.match(rows[2][1], /抛出/)
  assert.match(rows[3][1], /恢复/)
  assert.equal(new Set(rows.map(row => row[3])).size, 4)
  const hap = readFileSync('src/entry/build/default/outputs/default/entry-default-signed.hap')
  assert.equal(createHash('sha256').update(hap).digest('hex').toUpperCase(), rows[3][3])
  // Reuse observations only while the tracked application and probe inputs match.
  // The archived commit predates the move to external/.
  const revision = (...args) => execFileSync('git', args, { encoding: 'utf8' }).trim()
  const kernel = revision('rev-parse', baseline + ':kernel')
  assert.equal(revision('rev-parse', ':external/kernel'), kernel)
  assert.equal(revision('-C', 'external/kernel', 'rev-parse', 'HEAD'), kernel)
  assert.equal(revision('-C', 'external/kernel', 'status', '--porcelain'), '')
  const paths = ['src/entry', 'src/AppScope', 'tests/check_tablet_hap.py']
  execFileSync('git', ['diff', '--exit-code', '--name-only', baseline, '--', ...paths])
  assert.equal(execFileSync('git', ['ls-files', '--others', '--exclude-standard', '--', ...paths],
    { encoding: 'utf8' }), '')
})
