<script setup>
import {

} from 'element-plus'
import CrudPage from '../components/CrudPage.vue'

const fields = [
  { prop: 'coachId', label: '工号', required: true, key: true },
  { prop: 'name', label: '姓名', required: true },
  { prop: 'phone', label: '电话', required: true, minWidth: 135 },
  { prop: 'idCard', label: '身份证号', required: true }
]
const columns = [...fields.slice(0, 3), { prop: 'courseCount', label: '负责课程数' }]
</script>

<template>
  <CrudPage title="教练" resource="coaches" key-field="coachId" :columns="columns" :fields="fields"
            search-placeholder="工号 / 姓名 / 电话 / 身份证号" />
</template>
