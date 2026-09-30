// This file relates to internal XMOS infrastructure and should be ignored by external users

@Library('xmos_jenkins_shared_library@v0.54.0') _

getApproval()

def specifyFor(target, option, option_data = "") {
    switch(option) {
        case "tools":
            switch(target) {
                case "vx4":
                    return params.TOOLS_VERSION_VX
                    break
                default:
                    return params.TOOLS_VERSION_XS
            }
            break

        case "cmakeOpts":
            switch(target) {
                    case "native":
                        return "-DBUILD_NATIVE=ON"
                        break
                    case "vx4":
                        return "-DAPP_HW_TARGET=XK-EVK-XU416"
                        break
                    default:
                        return "-DAPP_HW_TARGET=XK-EVK-XU316"
            }
            break

        case "runBin":
            switch(target) {
                    case "native":
                        return "./${option_data}"
                        break
                    default:
                        return "xsim ${option_data}.xe"
            }
            break
        default:
            return "ERROR:"
    }
}

def buildAndTest(target) {
    try {
        dir(env.REPO_NAME) {
            stage('Checkout') { checkoutScmShallow() }

            stage('Build Examples') {
                dir("examples") {
                    xcoreBuild(
                        buildDir: "build_${target}",
                        toolsVersion: specifyFor(target, "tools"),
                        cmakeOpts: specifyFor(target, "cmakeOpts"),
                    )
                }
            } // stage('Build Examples')

            stage('Tests') {
                dir("tests") {
                    xcoreBuild(
                        buildDir: "build_${target}",
                        toolsVersion: specifyFor(target, "tools"),
                        cmakeOpts: specifyFor(target, "cmakeOpts"),
                    )
                    withTools( specifyFor(target, "tools") ) {
                        sh(
                            script: specifyFor(target, "runBin", "unit/bin/test_unit"),
                        )
                    }
                }
            } // stage('Tests')
        }
    } // try

    finally {
        xcoreCleanSandbox()
    } // finally

} // buildAndTest(target)

def repoChecksAndDocs() {
    try {
        dir(env.REPO_NAME) {
            stage('Checkout') { checkoutScmShallow() }

            stage('Repo Checks') {
                warnError("Repo checks failed") { runRepoChecks("${env.WORKSPACE}/${env.REPO_NAME}") }
            } // stage('Repo Checks')

            stage('Build Docs') { buildDocs() }

            stage('Archive') { archiveSandbox(env.REPO_NAME) }
        }
    } // try

    finally {
        xcoreCleanSandbox()
    } // finally

} // repoChecksAndDocs()

pipeline {
    agent none

    environment {
        REPO_NAME = "lib_jpeg"
    } // environment
    parameters {
        string(
            name: 'TOOLS_VERSION_XS',
            defaultValue: '15.3.1',
            description: 'XS XTC tools version'
        )
        string(
            name: 'TOOLS_VERSION_VX',
            defaultValue: '-j --repo arch_vx_slipgate -b master -a XTC 131',
            description: 'VX XTC tools version'
        )
        string(
            name: 'XMOSDOC_VERSION',
            defaultValue: 'v8.1.2',
            description: 'xmosdoc version'
        )
        string(
            name: 'INFR_APPS_VERSION',
            defaultValue: 'v3.6.0',
            description: 'The infr_apps version'
        )
        choice(
            name: 'TEST_LEVEL', choices: ['smoke', 'default', 'extended'],
            description: 'The level of test coverage to run'
        )
    } // parameters
    options {
        skipDefaultCheckout()
        timestamps()
        buildDiscarder(xmosDiscardBuildSettings(onlyArtifacts = false))
    } // options
    stages {
        stage("🏗️ Build and test") {
            steps {
                script {
                    parallel(
                        Native: { node('linux && x86_64')   { buildAndTest('native') } },
                        XS3:    { node('linux && x86_64')   { buildAndTest('xs3') } },
                        VX4:    { node('linux && x86_64')   { buildAndTest('vx4') } },
                        Docs:   { node('documentation')     { repoChecksAndDocs() } }
                    )
                }
            }
        }

        stage('🚀 Release') {
            when {
                expression { triggerRelease.isReleasable() }
            }
            steps {
                triggerRelease()
            }
        } // Release

    } // stages
} // pipeline