<script setup>
import { isAdmin } from '../auth'
import {
  ElAlert, ElButton, ElCard, ElDatePicker, ElDialog, ElForm, ElFormItem, ElInput, ElInputNumber,
  ElTable, ElTableColumn, ElText
} from 'element-plus'
import { ref, computed, onMounted } from 'vue'
import { useRoute } from 'vue-router'
import { api, options } from '../api'
import { useData, useAction } from '../useData'
import SearchSelect from '../components/SearchSelect.vue'

import { useClock } from '../useClock'

const now = useClock()
const { data, load, loading, error } = useData(async () => {
  const [sessions, courses, coaches, venues] = await Promise.all([
    api.get('/schedules'), options.courses(), options.coaches(), options.venues()
  ])
  return { sessions, courses, coaches, venues }
})
const { saving, submit } = useAction(load)
const day = ref('')
const keyword = ref('')
const sessions = computed(() => data.value.sessions?.filter(s => s.starts.startsWith(day.value || '') &&
  [s.courseName, s.coachName, s.venueName, s.courseNum].some(v => v.includes(keyword.value.trim()))) || [])
const visible = ref(false)
const form = ref({})
const venue = computed(() => data.value.venues?.find(v => v.value === form.value.venueId)?.raw)
const editing = ref(null)
function edit(row) {
  editing.value = row.sessionId
  form.value = { courseNum: row.courseNum, coachId: row.coachId, venueId: row.venueId,
    starts: row.starts, ends: row.ends, seats: row.seats }
  visible.value = true
}
function open() {
  editing.value = null
  form.value = { courseNum: '', coachId: '', venueId: '', starts: '', ends: '', seats: 1 }
  visible.value = true
}
function chooseCourse(value) {
  form.value.coachId = data.value.courses.find(c => c.value === value).raw.coachId
}
function save() {
  submit(async () => {
    if (editing.value) {
      await api.put('/schedules/' + editing.value, form.value)
      visible.value = false
      return '排课已更新'
    }
    const result = await api.post('/schedules', form.value)
    visible.value = false
    day.value = keyword.value = ''
    return '排课成功，排课号 ' + result.sessionId
  })
}
function remove(row) {
  submit(async () => {
    await api.del('/schedules/' + row.sessionId)
    return '已删除排课'
  }, '删除 ' + row.starts + ' 的「' + row.courseName + '」排课？')
}
const route = useRoute()
onMounted(() => { if (isAdmin.value && route.query.action === 'add') open() })
</script>

<template>
  <el-card shadow="never" v-loading="loading">
    <template #header>
      <div class="toolbar">
        <div class="toolbar-actions">
          <el-input v-model="keyword" clearable prefix-icon="Search" placeholder="课程 / 教练 / 场地" style="width:210px" />
          <el-date-picker v-model="day" value-format="YYYY-MM-DD" type="date" placeholder="全部日期" style="width:160px" />
        </div>
        <el-button v-if="isAdmin" type="primary" icon="Plus" @click="open">新增排课</el-button>
      </div>
    </template>
    <el-alert v-if="error" type="error" :title="error" />
    <el-table :data="sessions" border stripe empty-text="暂无排课">
      <el-table-column prop="sessionId" label="排课号" width="170" />
      <el-table-column prop="courseName" label="课程" min-width="115" />
      <el-table-column prop="coachName" label="教练" min-width="90" />
      <el-table-column prop="venueName" label="场地" min-width="95" />
      <el-table-column prop="starts" label="开始时间" width="178" />
      <el-table-column prop="ends" label="结束时间" width="178" />
      <el-table-column label="已约 / 上限" width="108">
        <template #default="{row}">{{ row.booked }} / {{ row.seats }}</template>
      </el-table-column>
      <el-table-column v-if="isAdmin" label="操作" fixed="right" width="200">
        <template #default="{row}">
          <el-text v-if="now >= row.ends" type="info">已结束</el-text>
          <el-text v-else-if="now >= row.starts" type="info">上课中</el-text>
          <el-text v-else-if="row.booked >= row.seats" type="warning">已满员</el-text>
          <el-button v-else link type="primary" @click="$router.push({ path:'/bookings', query:{ sessionId:row.sessionId } })">预约</el-button>
          <el-button link @click="edit(row)">编辑</el-button>
          <el-button link type="danger" :disabled="!!row.booked || saving" @click="remove(row)">删除</el-button>
        </template>
      </el-table-column>
    </el-table>
  </el-card>

  <el-dialog v-if="isAdmin" v-model="visible" :title="editing ? '编辑排课' : '新增排课'" width="480px" :close-on-click-modal="false">
    <el-form label-width="110px" @submit.prevent>
      <el-form-item label="课程" required>
        <SearchSelect v-model="form.courseNum" :items="data.courses" @change="chooseCourse" no-data-text="请先添加课程" />
      </el-form-item>
      <el-form-item label="教练" required><SearchSelect v-model="form.coachId" :items="data.coaches" /></el-form-item>
      <el-form-item label="场地" required>
        <SearchSelect v-model="form.venueId" :items="data.venues" @change="form.seats = venue.capacity" no-data-text="请先添加场地" />
      </el-form-item>
      <el-form-item v-for="(label, key) in { starts:'开始时间', ends:'结束时间' }" :key="key" :label="label" required>
        <el-date-picker v-model="form[key]" type="datetime" format="YYYY-MM-DD HH:mm" value-format="YYYY-MM-DD HH:mm:ss"
                        placeholder="选择日期与时间" style="width:100%" />
      </el-form-item>
      <el-form-item label="人数上限" required>
        <el-input-number v-model="form.seats" :min="1" :max="venue?.capacity || 100000" :precision="0" />
      </el-form-item>
    </el-form>
    <template #footer>
      <el-button @click="visible = false">取消</el-button>
      <el-button type="primary" :loading="saving" :disabled="!Object.values(form).every(Boolean)" @click="save">{{ editing ? '保存' : '确认排课' }}</el-button>
    </template>
  </el-dialog>
</template>
