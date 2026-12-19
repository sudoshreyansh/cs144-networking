#!/usr/bin/env node
import * as cdk from 'aws-cdk-lib/core';
import { CdkEnvStack } from '../lib/cdk-env-stack';

const app = new cdk.App();
new CdkEnvStack(app, 'CdkEnvStack', {
  env: { account: process.env.CDK_DEFAULT_ACCOUNT, region: process.env.CDK_DEFAULT_REGION },
});
