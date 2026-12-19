import * as cdk from 'aws-cdk-lib/core';
import { Construct } from 'constructs';
import * as ec2 from 'aws-cdk-lib/aws-ec2'

export class CdkEnvStack extends cdk.Stack {
  constructor(scope: Construct, id: string, props?: cdk.StackProps) {
    super(scope, id, props);

    // 1. Public-only VPC (avoids ~$32/mo NAT Gateway costs for a dev box)
    const vpc = new ec2.Vpc(this, 'DevVpc', {
      maxAzs: 2,
      natGateways: 0,
      subnetConfiguration: [
        {
          name: 'Public',
          subnetType: ec2.SubnetType.PUBLIC,
          cidrMask: 24,
        },
      ],
    });

    // 2. Security Group allowing SSH and outbound internet access
    const sg = new ec2.SecurityGroup(this, 'DevSecurityGroup', {
      vpc,
      description: 'Allow SSH access to dev EC2 instance',
      allowAllOutbound: true,
    });

    // Note: Replace Peer.anyIpv4() with Peer.ipv4('YOUR_IP/32') for tighter security
    sg.addIngressRule(ec2.Peer.anyIpv4(), ec2.Port.tcp(22), 'Allow SSH');

    // 3. Import or create an EC2 Key Pair for SSH access
    // Run first in AWS CLI: aws ec2 create-key-pair --key-name dev-ec2-key --query 'KeyMaterial' --output text > dev-ec2-key.pem
    const keyPair = ec2.KeyPair.fromKeyPairName(this, 'DevKeyPair', 'dev-ec2-key');

    // 4. Latest official Ubuntu 24.04 LTS (Noble) ARM64 AMI via AWS SSM Parameter Store
    const ubuntuArmAmi = ec2.MachineImage.fromSsmParameter(
    '/aws/service/canonical/ubuntu/server/24.04/stable/current/amd64/hvm/ebs-gp3/ami-id',
      { os: ec2.OperatingSystemType.LINUX }
    );

    // 5. EC2 Instance
    const instance = new ec2.Instance(this, 'DevUbuntuInstance', {
      vpc,
      vpcSubnets: { subnetType: ec2.SubnetType.PUBLIC },
      associatePublicIpAddress: true,
      instanceType: ec2.InstanceType.of(ec2.InstanceClass.T3A, ec2.InstanceSize.MICRO),
      machineImage: ubuntuArmAmi,
      securityGroup: sg,
      keyPair,
      blockDevices: [
        {
          deviceName: '/dev/sda1',
          volume: ec2.BlockDeviceVolume.ebs(8, {
            volumeType: ec2.EbsDeviceVolumeType.GP3,
            deleteOnTermination: true
          }),
        },
      ],
    });

    // Output the Public IP and ready-to-run SSH command
    new cdk.CfnOutput(this, 'InstancePublicIp', {
      value: instance.instancePublicIp,
    });

    new cdk.CfnOutput(this, 'SshCommand', {
      value: `ssh -i dev-ec2-key.pem ubuntu@${instance.instancePublicIp}`,
    });
  }
}
