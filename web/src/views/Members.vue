<script setup>
import {
  ElAlert, ElButton
} from 'element-plus'
import { computed } from 'vue'
import CrudPage from '../components/CrudPage.vue'
import { options } from '../api'
import { useData } from '../useData'

const { data: types, error } = useData(options.types, [])
const columns = [
  { prop: 'memberId', label: '卡号', minWidth: 185 },
  { prop: 'name', label: '姓名' },
  { prop: 'phone', label: '电话', minWidth: 135 },
  { prop: 'typeName', label: '会员类型' },
  { prop: 'percent', label: '实付比例', suffix: '%' },
  { prop: 'balance', label: '账户余额', money: true, minWidth: 125 }
]
const fields = computed(() => [
  { prop: 'name', label: '姓名', required: true },
  { prop: 'phone', label: '电话', required: true },
  { prop: 'idCard', label: '身份证号', required: true },
  { prop: 'typeId', label: '会员类型', options: types.value, required: true, default: types.value[0]?.value },
  { prop: 'initial', label: '初始充值', money: true, addOnly: true, default: '0' }
])
</script>

<template>
  <el-alert v-if="error" type="error" :title="error" />
  <el-alert v-else-if="!types.length" type="info" :closable="false">
    注册前请先在 <router-link to="/member-types?action=add">会员类型与折扣</router-link> 中添加会员类型。
  </el-alert>
  <CrudPage title="会员" resource="members" key-field="memberId" :columns="columns" :fields="fields"
            search-placeholder="卡号 / 姓名 / 电话 / 身份证号" :action-width="180">
    <template #actions="{ row }">
      <el-button link type="primary" @click="$router.push({ path: '/accounts', query: { memberId: row.memberId } })">账户</el-button>
    </template>
  </CrudPage>
</template>
