#include <jni.h>
#include <vulkan/vulkan.h>
#include <vector>
#include <stdexcept>
#include <string>

namespace {
constexpr uint32_t code[] =
#include "scene.inc"
;
constexpr unsigned count = 640 * 360;
constexpr VkDeviceSize bytes = count * sizeof(jint);
#define CHECK(call) do { VkResult r=(call); if(r!=VK_SUCCESS) throw std::runtime_error( \
    std::string(#call).substr(0,std::string(#call).find('('))+" / VkResult "+std::to_string(r)); } while(0)

struct Test {
    VkInstance instance{};
    VkDevice dev{};
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    VkDescriptorSetLayout layout{};
    VkDescriptorPool pool{};
    VkPipelineLayout pl{};
    VkPipeline pipeline{};
    VkShaderModule shader{};
    VkCommandPool commands{};

    ~Test() {
        if(dev){
            vkDeviceWaitIdle(dev);
            vkDestroyCommandPool(dev,commands,nullptr);
            vkDestroyPipeline(dev,pipeline,nullptr);
            vkDestroyShaderModule(dev,shader,nullptr);
            vkDestroyPipelineLayout(dev,pl,nullptr);
            vkDestroyDescriptorPool(dev,pool,nullptr);
            vkDestroyDescriptorSetLayout(dev,layout,nullptr);
            vkDestroyBuffer(dev,buffer,nullptr);
            vkFreeMemory(dev,memory,nullptr);
            vkDestroyDevice(dev,nullptr);
        }
        if(instance) vkDestroyInstance(instance,nullptr);
    }

    std::string run(JNIEnv* env, jintArray output) {
        VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        CHECK(vkCreateInstance(&ci,nullptr,&instance));
        uint32_t n=0;
        CHECK(vkEnumeratePhysicalDevices(instance,&n,nullptr));
        if(!n) throw std::runtime_error("Nenhum dispositivo Vulkan");
        std::vector<VkPhysicalDevice> devices(n);
        CHECK(vkEnumeratePhysicalDevices(instance,&n,devices.data()));
        VkPhysicalDevice gpu{};
        uint32_t family=0;
        for(auto candidate:devices){
            vkGetPhysicalDeviceQueueFamilyProperties(candidate,&n,nullptr);
            std::vector<VkQueueFamilyProperties> props(n);
            vkGetPhysicalDeviceQueueFamilyProperties(candidate,&n,props.data());
            for(uint32_t i=0;i<n;i++) if(props[i].queueFlags & VK_QUEUE_COMPUTE_BIT){
                gpu=candidate; family=i; break;
            }
            if(gpu) break;
        }
        if(!gpu) throw std::runtime_error("Sem fila de computação Vulkan");
        VkPhysicalDeviceProperties info;
        vkGetPhysicalDeviceProperties(gpu,&info);
        float priority=1;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueFamilyIndex=family; qi.queueCount=1; qi.pQueuePriorities=&priority;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.queueCreateInfoCount=1; di.pQueueCreateInfos=&qi;
        CHECK(vkCreateDevice(gpu,&di,nullptr,&dev));
        VkQueue queue;
        vkGetDeviceQueue(dev,family,0,&queue);

        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size=bytes; bi.usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        CHECK(vkCreateBuffer(dev,&bi,nullptr,&buffer));
        VkMemoryRequirements req;
        vkGetBufferMemoryRequirements(dev,buffer,&req);
        VkPhysicalDeviceMemoryProperties props;
        vkGetPhysicalDeviceMemoryProperties(gpu,&props);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize=req.size;
        for(;ai.memoryTypeIndex<props.memoryTypeCount;ai.memoryTypeIndex++){
            auto i=ai.memoryTypeIndex;
            if((req.memoryTypeBits&(1u<<i)) &&
               (props.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)) break;
        }
        if(ai.memoryTypeIndex==props.memoryTypeCount) throw std::runtime_error("Sem memória mapeável");
        CHECK(vkAllocateMemory(dev,&ai,nullptr,&memory));
        CHECK(vkBindBufferMemory(dev,buffer,memory,0));

        VkDescriptorSetLayoutBinding binding{0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr};
        VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        li.bindingCount=1; li.pBindings=&binding;
        CHECK(vkCreateDescriptorSetLayout(dev,&li,nullptr,&layout));
        VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1};
        VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        pi.maxSets=1; pi.poolSizeCount=1; pi.pPoolSizes=&size;
        CHECK(vkCreateDescriptorPool(dev,&pi,nullptr,&pool));
        VkDescriptorSetAllocateInfo si{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        si.descriptorPool=pool; si.descriptorSetCount=1; si.pSetLayouts=&layout;
        VkDescriptorSet set;
        CHECK(vkAllocateDescriptorSets(dev,&si,&set));
        VkDescriptorBufferInfo db{buffer,0,bytes};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet=set; write.descriptorCount=1;
        write.descriptorType=binding.descriptorType; write.pBufferInfo=&db;
        vkUpdateDescriptorSets(dev,1,&write,0,nullptr);
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.setLayoutCount=1; pli.pSetLayouts=&layout;
        CHECK(vkCreatePipelineLayout(dev,&pli,nullptr,&pl));
        VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        sm.codeSize=sizeof(code); sm.pCode=code;
        CHECK(vkCreateShaderModule(dev,&sm,nullptr,&shader));
        VkComputePipelineCreateInfo cp{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cp.layout=pl; cp.stage.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        cp.stage.stage=VK_SHADER_STAGE_COMPUTE_BIT; cp.stage.module=shader; cp.stage.pName="main";
        CHECK(vkCreateComputePipelines(dev,VK_NULL_HANDLE,1,&cp,nullptr,&pipeline));

        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pci.queueFamilyIndex=family;
        CHECK(vkCreateCommandPool(dev,&pci,nullptr,&commands));
        VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ca.commandPool=commands; ca.commandBufferCount=1;
        VkCommandBuffer cmd;
        CHECK(vkAllocateCommandBuffers(dev,&ca,&cmd));
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        CHECK(vkBeginCommandBuffer(cmd,&begin));
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pipeline);
        vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&set,0,nullptr);
        vkCmdDispatch(cmd,80,45,1);
        VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
        barrier.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT; barrier.dstAccessMask=VK_ACCESS_HOST_READ_BIT;
        vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&barrier,0,nullptr,0,nullptr);
        CHECK(vkEndCommandBuffer(cmd));
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount=1; submit.pCommandBuffers=&cmd;
        CHECK(vkQueueSubmit(queue,1,&submit,VK_NULL_HANDLE));
        CHECK(vkQueueWaitIdle(queue));
        void* data=nullptr;
        CHECK(vkMapMemory(dev,memory,0,VK_WHOLE_SIZE,0,&data));
        VkMappedMemoryRange range{VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE};
        range.memory=memory; range.size=VK_WHOLE_SIZE;
        auto result=vkInvalidateMappedMemoryRanges(dev,1,&range);
        if(result==VK_SUCCESS) env->SetIntArrayRegion(output,0,count,static_cast<jint*>(data));
        vkUnmapMemory(dev,memory);
        CHECK(result);
        return std::string(info.deviceName)+" · Vulkan "+std::to_string(VK_VERSION_MAJOR(info.apiVersion))+
               "."+std::to_string(VK_VERSION_MINOR(info.apiVersion));
    }
};
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_grandv_vktest_MainActivity_render(JNIEnv* env,jobject,jintArray output){
    try{
        if(!output || env->GetArrayLength(output)!=count) throw std::runtime_error("Tamanho inválido");
        auto result=Test{}.run(env,output);
        return env->ExceptionCheck()?nullptr:env->NewStringUTF(result.c_str());
    }catch(const std::exception& e){
        env->ThrowNew(env->FindClass("java/lang/IllegalStateException"),e.what());
        return nullptr;
    }
}