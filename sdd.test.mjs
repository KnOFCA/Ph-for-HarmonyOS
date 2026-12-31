import test from 'node:test'
import assert from 'node:assert/strict'
import { execFileSync, spawnSync } from 'node:child_process'
import { mkdtempSync, rmSync, writeFileSync, readFileSync, readdirSync } from 'node:fs'
import { tmpdir } from 'node:os'
import { join } from 'node:path'
import { fileURLToPath } from 'node:url'

test('建卡、失败、修复、过期、阻塞和历史保留', t => {
  const cwd = mkdtempSync(join(tmpdir(), 'lite-test-'))
  t.after(() => rmSync(cwd, { recursive: true, force: true }))
  execFileSync('git', ['init', '-q'], { cwd })
  const script = fileURLToPath(new URL('sdd.mjs', import.meta.url))
  function verify(action, code) {
    const r = spawnSync(process.execPath, [script, action, 'trim'], { cwd, encoding: 'utf8' })
    assert.equal(r.status, code, r.stdout + r.stderr)
  }
  verify('new', 0)
  verify('new', 2)
  verify('check', 2)
  const file = join(cwd, '.sdd/trim/task.json')
  const card = JSON.parse(readFileSync(file))
  const save = () => writeFileSync(file, JSON.stringify(card))
  card.goal = '去掉首尾空格'
  card.outOfScope = '大小写转换'
  for (const [i, input] of [' A ', 'A'].entries()) {
    card.checks[i].expect = JSON.stringify(input) + ' => A'
    card.checks[i].argv = [process.execPath, '-e', "require('assert').equal(require('./trim.cjs')('" + input + "'),'A')"]
  }
  save()
  verify('status', 2)
  const src = join(cwd, 'trim.cjs')
  writeFileSync(src, 'module.exports=s=>s')
  verify('check', 1)
  verify('status', 1)
  writeFileSync(src, 'module.exports=s=>s.trim()')
  verify('check', 0)
  verify('status', 0)
  writeFileSync(src, 'module.exports=s=>s.trim()\n')
  verify('status', 2)
  verify('check', 0)
  card.checks[1].argv = []
  save()
  verify('status', 2)
  verify('check', 2)
  card.checks[1].argv = ['nonexistent-lite-command-123']
  save()
  verify('check', 2)
  const runs = join(cwd, '.sdd/trim/runs')
  assert.equal(readdirSync(runs).length, 5)
  writeFileSync(join(runs, '9999999999999.json.pending'), '')
  verify('status', 2)
})

test('子模块未初始化、版本变化和未提交修改均阻止沿用结果', t => {
  const cwd = mkdtempSync(join(tmpdir(), 'lite-submodule-'))
  t.after(() => rmSync(cwd, { recursive: true, force: true }))
  const git = (...args) => execFileSync('git', args, { cwd, encoding: 'utf8' }).trim()
  const script = fileURLToPath(new URL('sdd.mjs', import.meta.url))
  const run = (action, code, pattern) => {
    const r = spawnSync(process.execPath, [script, action, 'links'], { cwd, encoding: 'utf8' })
    assert.equal(r.status, code, r.stdout + r.stderr)
    if (pattern) assert.match(r.stderr, pattern)
  }
  git('init', '-q')
  git('init', '-q', 'dep')
  const commit = () => git('-C', 'dep', '-c', 'user.name=Test', '-c', 'user.email=test@example.org',
    'commit', '-q', '--allow-empty', '-m', 'test')
  commit()
  const head = git('-C', 'dep', 'rev-parse', 'HEAD')
  git('update-index', '--add', '--cacheinfo', '160000', head, 'dep')
  run('new', 0)
  const file = join(cwd, '.sdd/links/task.json')
  const task = JSON.parse(readFileSync(file))
  task.goal = '验证子模块'
  task.outOfScope = '不更新依赖'
  for (const c of task.checks) {
    c.expect = '读取当前子模块 HEAD'
    c.argv = ['git', '-C', 'dep', 'rev-parse', '--verify', 'HEAD']
  }
  writeFileSync(file, JSON.stringify(task))
  run('check', 0)
  run('status', 0)
  commit()
  run('status', 2, /输入已变化/)
  writeFileSync(join(cwd, 'dep', 'untracked'), 'modified')
  run('check', 2, /未提交/)
  git('update-index', '--add', '--cacheinfo', '160000', head, 'absent')
  git('update-index', '--force-remove', 'dep')
  run('check', 2, /未初始化.*absent/)
})
