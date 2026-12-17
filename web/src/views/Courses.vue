<script setup>
import { isAdmin } from '../auth'
import {
  ElAlert
} from 'element-plus'
import { computed } from 'vue'
import CrudPage from '../components/CrudPage.vue'
import { options } from '../api'
import { useData } from '../useData'

const { data: coaches, error } = useData(options.coaches, [])
const columns = [
  { prop: 'courseNum', label: '课程号' },
  { prop: 'name', label: '课程名称' },
  { prop: 'coachName', label: '默认教练' },
  { prop: 'coachId', label: '教练工号' },
  { prop: 'price', label: '每课时单价', money: true, minWidth: 120 }
]
const fields = computed(() => [
  { ...columns[0], key: true, required: true },
  { ...columns[1], required: true },
  { prop: 'coachId', label: '默认教练', options: coaches.value, required: true },
  { ...columns[4], required: true }
])
</script>

<template>
  <el-alert v-if="error" type="error" :title="error" />
  <el-alert v-else-if="isAdmin && !coaches.length" title="请先在教练管理中添加教练，再创建课程。" />
  <CrudPage title="课程" resource="courses" key-field="courseNum" :columns="columns" :fields="fields"
            search-placeholder="课程号 / 名称 / 教练" />
</template>
