<script setup>
import {
  ElAlert, ElButton, ElCard, ElDialog, ElForm, ElFormItem, ElOption, ElSelect, ElTable,
  ElTableColumn, ElTag
} from 'element-plus'
import { ref, computed, onMounted, watch } from 'vue'
import { useRoute } from 'vue-router'
import { api, options } from '../api'
import { useData, useAction } from '../useData'
import SearchSelect from '../components/SearchSelect.vue'

import { useClock } from '../useClock'

const now = useClock()
const { data, load, loading, error } = useData(async () => {
  const [members, sessions, bookings, credits] = await Promise.all([
    options.members(), api.get('/schedules'), api.get('/bookings'), api.get('/credits')
  ])
  return { members, sessions, bookings, credits }
})
// 跨过结束时间时刷新后端统计, 释放未到课预约占用的课时.
watch(now, (time, previous) => {
  if (data.value.sessions?.some(s => previous < s.ends && s.ends <= time)) load()
})
const { saving, submit } = useAction(load)
const statusTypes = { 待签到: 'warning', 已签到: 'success', 未到课: 'info' }
const status = ref('')
const card = ref('')
const rows = computed(() => data.value.bookings?.filter(b =>
  (!status.value || b.status === status.value) && (!card.value || b.memberId === card.value)) || [])
const sessionId = ref()
const visible = ref(false)
const sessions = computed(() => data.value.sessions?.filter(s => s.starts > now.value).map(s => ({
  value: s.sessionId, raw: s, disabled: s.booked >= s.seats,
  label: '#' + s.sessionId + ' ' + s.starts + ' · ' + s.courseName + ' · ' + s.coachName +
    (s.booked >= s.seats ? '（已满）' : '（余 ' + (s.seats - s.booked) + ' 位）')
})))
const session = computed(() => sessions.value?.find(o => o.value === sessionId.value)?.raw)
const available = computed(() => data.value.credits?.find(c =>
  c.memberId === card.value && c.courseNum === session.value?.courseNum)?.available || 0)
function open(id) {
  sessionId.value = id
  visible.value = true
}
const route = useRoute()
onMounted(() => {
  if (route.query.sessionId || route.query.action === 'add') open(Number(route.query.sessionId) || undefined)
})
function book() {
  submit(async () => {
    await api.post('/bookings', { memberId: card.value, sessionId: sessionId.value })
    visible.value = false
    status.value = ''
    return '预约成功'
  })
}
function change(row, checkin) {
  const path = '/bookings/' + row.bookingId
  submit(async () => {
    if (checkin) await api.post(path + '/checkin')
    else await api.del(path)
    return checkin ? '签到成功，已核销 1 课时' : '预约已取消'
  }, row.memberName + ' · ' + row.courseName + ' · ' + row.starts +
     (checkin ? '，确认签到并核销 1 课时？' : '，确认取消预约？'))
}
</script>

<template>
  <el-card shadow="never" v-loading="loading">
    <template #header>
      <div class="toolbar">
        <div class="toolbar-actions">
          <SearchSelect v-model="card" :items="data.members" clearable placeholder="全部会员 · 姓名或卡号" style="width:230px" />
          <el-select v-model="status" clearable placeholder="全部状态" style="width:135px">
            <el-option v-for="(_, name) in statusTypes" :key="name" :value="name" />
          </el-select>
          <el-button icon="Refresh" @click="load">刷新</el-button>
        </div>
        <el-button icon="Plus" type="primary" @click="open()">新增预约</el-button>
      </div>
    </template>
    <el-alert v-if="error" type="error" :title="error" />
    <el-table :data="rows" stripe border empty-text="暂无预约">
      <el-table-column prop="memberName" label="会员" min-width="95" />
      <el-table-column prop="memberId" label="卡号" width="180" />
      <el-table-column prop="sessionId" label="排课号" width="170" />
      <el-table-column prop="courseName" label="课程" min-width="115" />
      <el-table-column prop="starts" label="上课时间" width="178" />
      <el-table-column label="状态" width="92">
        <template #default="{row}"><el-tag :type="statusTypes[row.status]">{{ row.status }}</el-tag></template>
      </el-table-column>
      <el-table-column label="签到时间" width="178">
        <template #default="{row}">{{ row.checked || '—' }}</template>
      </el-table-column>
      <el-table-column label="操作" fixed="right" width="150">
        <template #default="{row}">
          <template v-if="row.status === '待签到' && now < row.ends">
            <el-button v-if="now >= row.starts" link type="primary" :disabled="saving" @click="change(row,true)">签到</el-button>
            <el-button v-else link type="danger" :disabled="saving" @click="change(row,false)">取消预约</el-button>
          </template>
          <span v-else>—</span>
        </template>
      </el-table-column>
    </el-table>
  </el-card>

  <el-dialog v-model="visible" title="新增预约" width="555px">
    <el-form label-width="75px" @submit.prevent>
      <el-form-item label="会员" required>
        <SearchSelect v-model="card" :items="data.members" placeholder="姓名或卡号" no-data-text="请先注册会员" />
      </el-form-item>
      <el-form-item label="排课" required>
        <SearchSelect v-model="sessionId" :items="sessions" placeholder="选择上课时间和课程" no-data-text="暂无可预约排课" />
        <div v-if="session" class="hint">{{ session.venueName }} · 结束于 {{ session.ends }}</div>
      </el-form-item>
      <el-alert v-if="card && session" :closable="false" :type="available ? 'info' : 'warning'"
                :title="available ? '可预约 ' + available + ' 课时，签到时核销 1 课时' : '可预约课时不足，请先购课或检查待签到预约。'" />
    </el-form>
    <template #footer>
      <el-button @click="visible = false">取消</el-button>
      <el-button type="primary" :loading="saving" :disabled="!session || !available || session.booked >= session.seats"
                 @click="book">确认预约</el-button>
    </template>
  </el-dialog>
</template>
