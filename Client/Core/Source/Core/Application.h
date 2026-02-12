#pragma once

#include "Layer.h"
#include "Window.h"
#include "Event.h"

#include <glm/glm.hpp>

#include <string>
#include <memory>
#include <vector>

#include "LayerStack.h"

namespace Core {

	struct ApplicationSpecification
	{
		std::string Name = "Application";
		WindowSpecification WindowSpec;
	};

	class Application
	{
	public:
		Application(const ApplicationSpecification& specification = ApplicationSpecification());
		~Application();

		void Run();
		void Stop();

		void RaiseEvent(Event& event);

		template<typename TLayer, typename ...Args>
		requires(std::is_base_of_v<Layer, TLayer>)
		void PushLayer(Args&& ...args)
		{
			m_LayerStack.PushLayer<TLayer>(std::forward<Args>(args)...);
		}

		template<typename TLayer>
		requires(std::is_base_of_v<Layer, TLayer>)
		TLayer* GetLayer()
		{
			return m_LayerStack.GetLayer<TLayer>();
		}

		glm::vec2 GetFramebufferSize() const;

		std::shared_ptr<Window> GetWindow() const { return m_Window; }

		static Application& Get();
		static float GetTime();
	private:
		LayerStack m_LayerStack;
		ApplicationSpecification m_Specification;
		std::shared_ptr<Window> m_Window;
		bool m_Running = false;


		friend class Layer;
	};

}
